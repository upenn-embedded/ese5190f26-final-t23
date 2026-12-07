# Read button commands from the board and control music on Windows
# Send the song info back to the board every second


import sys
sys.coinit_flags = 0   # must be before pycaw, or winrt get() can't work with pycaw

import time
import serial
import pyautogui
from pycaw.pycaw import AudioUtilities
from winrt.windows.media.control import GlobalSystemMediaTransportControlsSessionManager


# Windows master volume, used to read the actual volume
volume = AudioUtilities.GetSpeakers().EndpointVolume

"""
Uart message format:

5 Char + , + 5 Char + , + 1 Char + , + 3 Char + , + 20 Char + , + 4 Char + \n
current time, total time, playback state, volume, song title, clock
All the time are in seconds
Playback state: 0 = stopped, 1 = playing, 2 = paused
Volume: 000 ~ 100 (%)
Clock: PC time now, HHMM (24 hour), 14:32 -> "1432"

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


def get_session():
    # Ask Windows for a new media manager every time
    # A manager kept from the start can give an old play / pause state
    manager = GlobalSystemMediaTransportControlsSessionManager.request_async().get()
    return manager.get_current_session()


def get_title():
    # Title of the song playing now, None if no music app
    session = get_session()
    if session == None:
        return None
    return session.try_get_media_properties_async().get().title


def previous_track():
    # Most players (like Spotify) only go back to the start of the song
    # if it played more than ~3 s. Then the title does not change,
    # so press "previous" once more to really go to the previous song.
    before = get_title()
    pyautogui.press("prevtrack")

    # Wait up to 1 s for the player to change the song
    for i in range(10):
        time.sleep(0.1)
        if get_title() != before:
            return

    pyautogui.press("prevtrack")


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
    # Cut it if too long, center it with spaces if too short
    # "Walk In The Park" (16) -> 2 spaces + title + 2 spaces
    title = title.replace("\n", " ").replace("\r", " ")
    title = title.strip()[:20].center(20)

    # Clock for the LCD, PC time now, 14:32 -> "1432"
    clock_text = time.strftime("%H%M")

    message = position_text + "," + total_text + "," + str(state) + "," + vol_text + "," + title + "," + clock_text + "\n"

    # Convert to 8 bit ASCII bytes, Chinese letters become '?'
    return message.encode("ascii", "replace")


def get_song_info():
    vol = get_volume()
    session = get_session()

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
port = sys.argv[1] if len(sys.argv) > 1 else "COM6"
ser = serial.Serial(port, 9600, timeout=0.1)
print("Start listening...")

# Send the song info every 0.5 s
SEND_TIME = 0.5

last_send = 0

while True:
    cmd = ser.readline().decode(errors="ignore").strip()

    if cmd != "":
        print("Got:", cmd)

    # Return ACK if command is vaild
    if cmd in ["PT", "NT", "PM", "RM", "+2", "+1", "-2", "-1"]:
        ser.write(ACK)

    if cmd == "PT":
        previous_track()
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

    # After a command, send the new info 0.3 s later (not wait for the next 0.5 s)
    # The music app needs a short time to change its state
    if cmd in ["PT", "NT", "PM", "RM", "+2", "+1", "-2", "-1"]:
        last_send = time.time() - SEND_TIME + 0.3

    # Send song info every 0.5 second
    if time.time() - last_send >= SEND_TIME:
        info = get_song_info()
        ser.write(info)
        last_send = time.time()