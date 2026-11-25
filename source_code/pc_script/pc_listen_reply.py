# Read button commands from the board and control music on Windows
# Send the song info back to the board every second


import sys
sys.coinit_flags = 0   # must be before pycaw, or winrt get() can't work with pycaw

import time
import serial
import pyautogui
from pycaw.pycaw import AudioUtilities
from winrt.windows.media.control import GlobalSystemMediaTransportControlsSessionManager


# Windows media manager, used to read the song name and time
manager = GlobalSystemMediaTransportControlsSessionManager.request_async().get()

# Windows master volume, used to read the actual volume
volume = AudioUtilities.GetSpeakers().EndpointVolume

"""
Uart message format:

5 Char + , + 5 Char + , + 1 Char + , + 3 Char + , + 20 Char + \n
current time, total time, playback state, volume, song title
All the time are in seconds
Playback state: 0 = stopped, 1 = playing, 2 = paused
Volume: 000 ~ 100 (%)

Convert from decimal to 8 bit

Command receieve format:
ASCII ACK + \n
"""

# ASCII ACK = 0x06, never shows up in a song title
ACK = b"\x06\n"


def get_volume():
    # 0.0 ~ 1.0 -> 0 ~ 100
    return round(volume.GetMasterVolumeLevelScalar() * 100)


def change_volume(amount):
    now = volume.GetMasterVolumeLevelScalar()

    new = now + amount
    if new > 1:
        new = 1
    if new < 0:
        new = 0

    volume.SetMasterVolumeLevelScalar(new, None)
    print("Volume:", round(new * 100), "%")


def make_message(position, total, state, vol, title):
    # Time can only have 5 digits
    if position > 99999:
        position = 99999
    if total > 99999:
        total = 99999

    # Time: 5 digits, add 0 in front, 83 -> "00083"
    position_text = str(int(position)).zfill(5)
    total_text = str(int(total)).zfill(5)

    # Volume: 3 digits, 45 -> "045"
    vol_text = str(vol).zfill(3)

    # Title: no new line inside, then exactly 20 letters (one LCD line)
    # Cut it if too long, add spaces at the end if too short
    title = title.replace("\n", " ").replace("\r", " ")
    title = title[:20].ljust(20)

    message = position_text + "," + total_text + "," + str(state) + "," + vol_text + "," + title + "\n"

    # Convert to 8 bit ASCII bytes, Chinese letters become '?'
    return message.encode("ascii", "replace")


def get_song_info():
    vol = get_volume()
    session = manager.get_current_session()

    # No music app is open
    if session == None:
        return make_message(0, 0, 0, vol, "Unavailable")

    song = session.try_get_media_properties_async().get()

    # App is open but no song info
    if song.title == "":
        return make_message(0, 0, 0, vol, "Unavailable")

    timeline = session.get_timeline_properties()

    position = timeline.position.total_seconds()
    total = timeline.end_time.total_seconds()

    # Windows playback status: 4 = playing, 5 = paused, others = stopped
    status = session.get_playback_info().playback_status
    if status == 4:
        state = 1
    elif status == 5:
        state = 2
    else:
        state = 0

    # Some players (like the browser) don't update the time while playing,
    # so add the seconds since the last update by ourselves
    if state == 1:
        position = position + (time.time() - timeline.last_updated_time.timestamp())

    if position > total:
        position = total

    return make_message(position, total, state, vol, song.title)


# timeout = 0.1 s, so readline() doesn't wait forever
ser = serial.Serial("COM5", 9600, timeout=0.1)
print("Start listening...")

last_send = 0

while True:
    cmd = ser.readline().decode(errors="ignore").strip()

    if cmd != "":
        print("Got:", cmd)

    # Return ACK if command is vaild
    if cmd in ["PT", "NT", "PM", "RM", "+2", "+1", "-2", "-1"]:
        ser.write(ACK)

    if cmd == "PT":
        pyautogui.press("prevtrack")
    elif cmd == "NT":
        pyautogui.press("nexttrack")
    elif cmd == "PM" or cmd == "RM":
        pyautogui.press("playpause")
    elif cmd == "+2":
        change_volume(0.10)
    elif cmd == "+1":
        change_volume(0.05)
    elif cmd == "-2":
        change_volume(-0.10)
    elif cmd == "-1":
        change_volume(-0.05)

    # Send song info every 1 second
    if time.time() - last_send >= 1:
        info = get_song_info()
        ser.write(info)
        last_send = time.time()
