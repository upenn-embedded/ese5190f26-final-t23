# Final Project

**Team Number:** 23

**Team Name:** Desk Music Controller

| Team Member Name | Email Address                |
| ---------------- | ---------------------------- |
| Luke Gao         | gao25@engineering.upenn.edu  |
| Liyan Luo        | ll0@engineering.upenn.edu    |
| Chi Zhang        | zc1207@engineering.upenn.edu |

**GitHub Repository URL:** [Repository URL](https://github.com/upenn-embedded/ese5190f26-final-t23)

**GitHub Pages Website URL:** [Website URL](https://upenn-embedded.github.io/ese5190f26-final-t23/)

## Final Project Proposal

### 1. Abstract

We propose a desk-mounted music controller that combines vibration sensing with capacitive touch input. We will use a piezoelectric sensor under table to detect taps for playing or pausing music and switching to the next or previous track. A touch slider will adjust the computer’s master volume, and a push button will let users disable tap detection during activities that cause strong vibrations.

We will use ATmega328PB to process the sensor inputs and send commands to the computer over a USB serial connection. We will write a script on the PC to receive these commands and control music playback and the master volume. The script will send the current track information, playback status, volume, and command acknowledgments back to the microcontroller. An LCD will display the music information and volume, while a thin RGB backlight panel will flash when the computer acknowledges any command.

### 2. Motivation

Changing music while studying or working often requires multiple clicks and switching to the music player. We want to make these actions easier by letting users control music directly from their desk with a few simple gestures. The LCD will show the current track and volume, while the RGB backlight will flash when the any command is recived. This visual feedback helps users check the music status and confirm that their commands were received.

This project is interesting because it turns a simple desk into an interactive music controller. The main engineering challenge is to distinguish intentional taps from vibrations caused by other activities. Our goal is to make the controller easy to use while avoiding unwanted commands.

### 3. System Block Diagram

![Block diagram](image/README/project_block_diagram.png)

### 4. Design Sketches

![Design sketch](image/README/design_sketch.png)

For the first version, we will use simple mounting materials to keep the components and wiring in place. If time allows, we will make a 3D-printed enclosure or assemble an enclosure from acrylic sheets to protect the electronics and improve the appearance.

### 5. Software Requirements Specification (SRS)

**5.1 Definitions, Abbreviations**

- Tap gesture: A sequence of intentional taps that represents a playback command.

**5.2 Functionality**

| ID     | Description                                                                                                                                                                                                                                                                                                                                                       |
| ------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SRS-01 | The MCU will recognize single, double, and triple taps as play/pause, next-track, and previous-track commands. Recognition accuracy shall be at least 90% across 30 trials, with 10 trials for each gesture                                                                                                                                                       |
| SRS-02 | The MCU will need to wait until the tap gesture is complete before sending the command.                                                                                                                                                                                                                                                                          |
| SRS-03 | Each press of the push button shall toggle tap detection on or off. When tap detection is disabled, the MCU shall discard any tap gesture input and send no new tap related commands. Slider control should not be affected.                                                                                                                                   |
| SRS-04 | The system shall adjust the computer’s current master volume based on the direction and distance of a slide gesture. (1 slide length should increase / decrease 5% of current master volume, 2 slide length should increase / decrease 10% of current master volume). When slide for 2 slide length, the MCU shall only send increase / decrease 10% command. |
| SRS-05 | The PC script shall receive from the MCU, respond with corresponding media or volume action, and return an acknowledgment after receiving a complete valid message.                                                                                                                                                                                             |
| SRS-06 | The PC script shall read and report the current track title, playback state, and actual master volume at least once per second. If track information is unavailable, the LCD shall show “Unavailable” instead of showing the previous valid title.                                                                                                             |
| SRS-07 | The RGB backlight shall flash within 100 ms after the MCU receives a valid acknowledgment from the PC. Detecting an input or sending a command alone should not trigger any LED flash.                                                                                                                                                                          |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions, Abbreviations**

- Piezoelectric sensor: A piezo vibration sensor that produces an electrical signal when it experiences vibration.

**6.2 Functionality**

| ID     | Description                                                                                                                                                                                                        |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| HRS-01 | The piezoelectric sensor shall include input protection and signal conditioning. The voltage at the MCU ADC input shall remain between min/max ADC input voltage.                                                 |
| HRS-02 | The touch slider shall communicate with the MCU through I2C and provide touch position readings. The touch slider shall distinguish at least 5 positions distributed along the slider’s length.                 |
| HRS-03 | A push button shall connect to an MCU GPIO input and provide distinct logic levels when pressed and released. The input shall have a defined idle state using a pull-up or pull-down resistor.                    |
| HRS-04 | A 1.8-inch TFT LCD shall communicate with the MCU through SPI. The display shall provide enough space to show at least 20 characters of a track title, playback state, and a master volume value from 0% to 100%. |
| HRS-05 | The RGB backlight panel shall have three independently controlled R / G / B through MOSFET circuits. Each channel shall support PWM brightness control.                                                           |
| HRS-06 | A USB-UART shall provide bidirectional communication between the MCU and the PC.                                                                                                                                  |

### 7. Bill of Materials (BOM)

We will use the ATmega328PB Xplained Mini as the main controller. It will read the sensor inputs, control the LCD and RGB backlight, and communicate with the PC.

For tap detection, we plan to use the Adafruit Small Enclosed Piezo (1740). We also included a Same Sky piezo element (CEB-20D64) as a backup option. We will test the sensor response on the plywood panel and use protection and filtering components before connecting the signal to the ADC.

For volume control, we selected the Bela Trill Bar (160701-BAR), which connects to the MCU through I2C. It will provide the touch position readings which we will calibarte for our purpose. A push button will let users enable or disable tap detection when other activities cause strong vibrations.

For visual feedback, we will use the Adafruit 1.8-inch color TFT LCD (358) provided in class to show the track information, playback status, and volume reported by the PC. The Adafruit RGB Full Color Backlight (6157) will flash when the PC acknowledges a command.

The parts currently priced in our spreadsheet total $23.27, including the backup piezo element. We will also need resistors, capacitors, MOSFET and materials for the plywood panel and stand. We will check the lab materials and update the BOM if additional purchases are needed.

BOM spreadsheet: [Project BOM](https://docs.google.com/spreadsheets/d/1iGcWBQWSuWtw9LaicSg2BeDqiH6diTZ1YuNMbKlNDpU/edit?gid=2071228825#gid=2071228825)

### 8. Final Demo Goals

The demonstration will take place indoors at a lab table. We will bring the assembled controller, a Windows 11 laptop with the PC script and media player ready to use. A small plywood panel on a stand will simulate a tabletop, and the piezoelectric sensor will be calibrated for this panel.

We will demonstrate tap gestures for playback control, sliding gestures for volume adjustment, and the button for enabling or disabling tap detection. The LCD will show the information reported by the PC, and the RGB backlight will flash when a command is acknowledged.

### 9. Sprint Planning

We will divide the main tasks into three parts for each member in the team. Member 1 will work on the piezoelectric sensor, tap detection, and the button for enabling or disabling tap input. Member B will work on the touch slider, LCD, and RGB backlight. Member C will work on the PC script, serial communication, and the plywood panel setup. Everyone will help with integration and testing and review each other's work.

| Milestone  | Functionality Achieved                                                                                                                                                                                                                                                                                                                                | Distribution of Work                                                                                                                                                                                                                                                |
| ---------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Sprint #1  | The goal is to make each main part work separately. The MCU should be able detect individual taps, read the slider and button, display test information on the LCD, and control the RGB backlight. The PC script should receive test commands and return music information and volume.                                                               | Member 1 will build and test the sensor circuit, basic tap detection, and button input. Member 2 will test the slider input, LCD, and RGB outputs. Member 3 will test PC music control and serial communication and prepare the plywood panel and stand.            |
| Sprint #2  | The goal is to connect the parts into a working system. Different taps will control playback. Sliding up or down will change the current volume based on the distance moved. The button will enable or disable tap detection. The LCD will show information returned by the PC, and the RGB backlight will flash after the PC acknowledges a command. | Member A will complete tap gesture detection. Member B will complete volume control, LCD display, and acknowledgment LED flash. Member C will connect the PC script to the MCU and test command and data communication . Everyone will test the complete system. |
| MVP Demo   | The main functions should be ready to demonstrate on the plywood panel. We will show playback control, volume adjustment, the button to switch on / off tap detection, and visual feedback.                                                                                                                                                          | Everyone will help check the setup, demonstrate the main functions, and explain our work. Also, each member should take any advise from the teaching team for further improvment.                                                                                  |
| Final Demo | The controller should be fully assembled with secure wiring and stable mounting. We will finish testing tap detection, background vibration, PC feedback before the demonstration.                                                                                                                                                                    | Each member will help to test all the functionality of the project, and fix any issue may occurred before final demo.                                                                                                                                              |

**This is the end of the Project Proposal section. The remaining sections will be filled out based on the milestone schedule.**

## Sprint Review #1

### Last week's progress

We completed HRS-05, HRS-06, and SRS-05.

- HRS-05: We set up the backlight output on the MCU. Since the RGB backlight panel has not arrived yet, we use a single LED to simulate it for now.
  - Testing: We tested all the seven of media control command. The LED flashed only after the MCU received the acknowledgment from the PC. With the PC script stopped, pressing the buttons did not light the LED, which proves that the flashes are depend only on the PC acknowledgement.
- HRS-06: We set up bidirectional communication between the MCU and the PC through the USB-UART at 9600 baud.
  - Testing: The current PC script will print out the recevied command and sends back acknoledgement. The MCU will flash the LED once the acknoledgment is received. In our test, PC script can print out correct recevied command according to different buttons press, and the led flashes once the valid command is recevied at the PC end.
- SRS-05: We wrote a PC script that receives commands from the MCU, runs the matching media or volume action, and sends an acknowledgment back to the MCU.
  - Testing: With music playing on the PC, we pressed each of the seven buttons. The PC script printed the correct command, and matching action happened (track change, play/pause, or volume change). The new master volume reported by the script matched the Windows volume. We also checked that messages that are not valid commands, PC will not send acknowledgment.

### Current state of project

All media control command from the MCU to the PC works as intended. When a button is pressed, the MCU sends a command over UART. The PC script runs according to the command type, volume up/down by 10% or 5%, next/previous track, or play/pause. For every valid command, the PC sends an acknowledgment character (A) back to the MCU. When the MCU receives the 'A', it flashes LED that simulates the RGB backlight.

**Requirement status**:

Completed: HRS-05 (simulated with an LED), HRS-06, SRS-05
Partially completed: SRS-04 (PC volume control done, slider gesture incomplete), SRS-07 (acknowledgment logic done with an LED, RGB backlight incomplete)
Not started: HRS-01, HRS-02, HRS-04, SRS-01, SRS-02, SRS-03, SRS-06

### Next week's plan

If most of our components arrive next week, we divided the work into three parts, and each of the member will work on different part:

- HRS-01, SRS-01, SRS-02: Build the input protection and signal conditioning circuit for the piezo sensor, then test and calibrate it. After that, start detecting single, double, and triple taps, and send each command only after the tap gesture is complete.
- HRS-04, SRS-06: Connect the TFT LCD over SPI. Extend the PC script to send the track title, playback state, and master volume to the MCU once per second, and show “Unavailable” when track information is not available.
- HRS-02, SRS-04: Read the capacitive slider over I2C, and map slide distance into the 5% and 10% volume commands.

## Sprint Review #2

### Last week's progress

We completed HRS-04, HRS-05, SRS-06, SRS-07, and the tap detection part (Partially: HRS-01, SRS-01, SRS-02).

- HRS-04: We connected the 1.8-inch TFT LCD to the MCU through SPI. The LCD shows the playback state and master volume on the top line, the track title in the middle, and a progress bar at the bottom. A small block on the bar shows the current position of the song. The title line can show 20 characters, which is one full line on the screen.
  - Testing: We played different songs on the PC and checked the LCD. The playback state (Playing / Paused / Stopped), the volume from 0% to 100%, and the first 20 characters of the title all matched what Windows showed. The block moved along the bar as the song played.
- HRS-05: The RGB backlight panel arrived this week, and we replaced the single LED with it. Each color is controlled by its own IRLB3813 N-MOSFET, with a current limiting resistor on each R/G/B channel. Each color uses a different timer for PWM: red uses Timer 1 interrupts on PD5, green uses Timer 2 on PD3, and blue uses Timer 3 on PD2. We did not use the pins that are already taken by the LCD.
  - Testing: We changed the PWM duty of each color one by one, and the brightness of each color changed without affecting the other two. We also checked that the LCD still worked normally with the backlight on.
- SRS-06: We extended the PC script to read the track title, playback state, and actual master volume from Windows, and send them to the MCU once per second. Each message has a fixed length, so the MCU can read each part by its position. If there is no track information, the PC sends "Unavailable" as the title.
  - Testing: We paused and played the music and changed the volume, and the LCD updated within one second each time. When we closed the music player, the LCD showed "Unavailable" instead of the last song title.
- SRS-07: When the MCU receives the acknowledgment from the PC, the RGB backlight goes from dark to bright and back to dark, and changes color from red to yellow, green, cyan, blue, purple, and back to red during that time. The whole flash takes about 2.4 seconds.
  - Testing: We sent all the commands from the MCU, and the backlight started to flash right after the PC sent back the acknowledgment. With the PC script stopped, sending commands did not make the backlight flash.
- Partially HRS-01, SRS-01, SRS-02: We connected the piezo sensor to ADC0 (PC0) through a 10k resistor. A 1M resistor and a 1N4733A 5.1 V Zener diode are connected across the piezo. The 1M resistor lets the piezo voltage go back to 0 after each tap, and the Zener diode limits the voltage so the ADC input stays in a safe range. The MCU reads the ADC and counts a tap when the value goes over a threshold. After each tap, we ignore the signal for 60 ms so one tap is not counted twice. When there is no new tap for 1000 ms, the gesture is done and the MCU sends the command. 1 tap is play/pause, 2 taps is next track, and 3 taps is previous track.
  - Testing: We did 10 trials for each gesture on the table. Single tap: 10/10, double tap: 10/10, triple tap: 9/10.

### Current state of project

The PC to MCU direction now works with the LCD. Every second, the PC script sends the current time, total time, playback state, volume, and title to the MCU, which the LCD will dispaly those information. We also changed the acknowledgment from the character 'A' to the ASCII ACK character (0x06), because a song title may contain the letter A and flash the backlight by mistake. The MCU now receives UART data with an interrupt and only reads a message after the whole line is received.

The RGB backlight panel replaced the LED, and it flashes with a color change after each acknowledgment. Tap detection works by itself in a separate test program, but it is not in the main code yet. Our capacitive touch slider has not arrived this week, so we could not start the slider part.

**Requirement status**:

Completed: HRS-01, HRS-04, HRS-05, HRS-06, SRS-01, SRS-02 (tested separately), SRS-05, SRS-06, SRS-07
Partially completed: SRS-04 (PC volume control done, slider gesture incomplete)
Not started: HRS-02, HRS-03, SRS-03

### Next week's plan

- SRS-01, SRS-02: Merge the tap detection into the main code, which taps, the LCD, the RGB backlight, and the PC communication can all work together. Then test again on the plywood panel to make sure the LCD and UART do not affect the tap timing.
- HRS-02, SRS-04: If the capacitive touch slider arrives, we will implement the slide input to control the volume.

## MVP Demo

MVP Demo slides: [Slide show URL](https://docs.google.com/presentation/d/1cBPtkNOH4MDcxNnz0us2kAc3yrapxSaa9KiOt3L3uiA/edit?usp=sharing)

### Verification:

#### SRS-01: Tap Gesture Recognition

> - The MCU shall recognize single, double, and triple taps as play/pause, next track, and previous track commands respectively.
> - Recognition accuracy shall be ≥ 90% across 30 trials (10 per gesture).

**Test video**: [30 trials video URL](https://drive.google.com/file/d/1p2_iLsscSIE0S2u560XtJjck-LpJOuiw/view?usp=sharing)

**Terminal output**:

![30 trials terminal image](image/README/30_trials.png)

**Test result**:

|     Gesture     |    Command    | Expected Output |    Trials    |   Correct   |    Accuracy    |
| :-------------: | :------------: | :-------------: | :----------: | :----------: | :-------------: |
|   Single tap   |  Play / Pause  | `PM` / `RM` |      10      |      10      |      100%      |
|   Double tap   |   Next track   |     `NT`     |      10      |      10      |      100%      |
|   Triple tap   | Previous track |     `PT`     |      10      |      9      |       90%       |
| **Total** |                |                | **30** | **29** | **96.7%** |

 **Result:** Overall accuracy is 96.7%, which meets the ≥ 90% requirement. The only error was the first triple-tap trial, which was misrecognized as a double tap (`NT`).

#### SRS-02: Send command after gesture complet

> The MCU shall wait until the tap gesture is complete before sending the command.

**Test video**: [SRS-2](https://drive.google.com/file/d/1cXrRoVeLWK4IwGyF6xIV0Vd_43N7hkF7/view?usp=sharing)

**Result**: The MCU shall send a control command to the PC only after tap input has stopped, indicating that the gesture is complete. if the tap input does not match any defined gesture, no command shall be sent.

#### SRS-03:

> Each press of the push button shall toggle tap detection on or off.
> When tap detection is disabled, the MCU shall discard any tap gesture input and send no new tap related commands. Slider control should not be affected.

**Test video**: [SRS-3](https://drive.google.com/file/d/1d9NAO07gPxoVNq9vEYiohR6VwxJd1lqD/view?usp=sharing)

**Result**: When the button is pressed, the MCU enables/disables the tap detection and displays the current state on the LCD, while volumn control is always enabled. It has been comfirmed in the video that tapping signal is not processed during tap-off mode, and sliding gestures on the trill bar can be correctly interpretted into volumn change.

#### SRS-04:

> The system shall adjust the computer’s current master volume based on the direction and distance of a slide gesture. (1 slide length should increase / decrease 5% of current master volume, 2 slide length should increase / decrease 10% of current master volume). When slide for 2 slide length, the MCU shall only send increase / decrease 10% command.

**Test video 1**: [SRS-4-1](https://drive.google.com/file/d/1SD6fwOX5AxNSzYHBFcVWZaAX4dsuxo7X/view?usp=sharing), [SRS-4-2](https://drive.google.com/file/d/1OL7Tx6w3TGXehmMnunnh7sPHliLRI2LT/view?usp=sharing)

**Result**: In the trill bar standalone test videos, we can see that the trill bar returns position values ranging from 0 to 3200. The raw data can be correctly interpretted into region number (0 to 4) and eventually be turned into volumn change commands (+/- 5% for one region difference for start/release positions, and +/- 10% for two). Such command updates are polled at a fixed interval in the main loop, and the result of which can be seen in SRS-3 test video.

#### SRS-05: PC Command Handling and Acknowledgment

> The PC script shall receive messages from the MCU and, upon receiving a complete and valid message, perform the corresponding media or volume action and return an acknowledgment to the MCU.

**Test video**: [SRS-5](https://drive.google.com/file/d/1yxcEPY5eTL4ye9PKpiAyzfgmBPhBOe3U/view?usp=sharing)

**Ternimal Output**:
 ![SRS5](image/README/SRS5.png)

**Result**: The test video shows that the PC script receives each complete message from the MCU, performs the corresponding media or volume action, and replies with `ACK` to the MCU.

#### SRS-06: Track Information Reporting

> The PC script shall read the current track title, playback state, and actual master volume, and report them to the MCU at least once per second. If track information is unavailable, the LCD shall display "Unavailable" instead of the previous valid title.

**Test video**: [SRS-6](https://drive.google.com/file/d/1PeFYZqSspx_NkadQuedGsyp01iYAlijI/view?usp=sharing)

**Result**: In the test, the LCD connected to the MCU can clearly show the track title, state, and current progression. When the track tile is unavailble, it will show on the LCD as "Unavailable".

#### SRS-07: Acknowledgment Feedback through RGB Backlight

> The RGB backlight shall flash within 100 ms after the MCU receives a valid acknowledgment from the PC. Detecting an input or sending a command alone shall not trigger an LED flash.

**Logic analyzer result**:
![zoomo out](image/README/SRS-7_out.png)
![zoom in](image/README/SRS-7_in.png)

**Result**:  Channel 0 is connected to PD0 (RXD0), the MCU's UART receive pin, and Channel 1 is connected to PD5, which controls the red LED channel (the first color in the flash sequence). The logic analyzer shows that the delay between the end of the `ACK` and the LED turning on is approximately 20.7 µs, well within the 100 ms requirement.

#### HRS-01: Piezo sensor input regulation

> - The piezoelectric sensor shall include input protection and signal conditioning.
> - The voltage at the MCU ADC input shall remain between min/max ADC input voltage.

**Circuit Diagram**:
![Piezoelectric sensor circuit diagram](image/README/Piezo_sensor_circuit.png)

**Oscilloscope image**:
![Piezoelectric sensor input voltage, multiple taps with filtered noise](image/README/Piezo_sensor_taps.jpg)

**Result:** With multiple taps, the input voltage of the piezoelectric sensor ranges from -330mV to 630mV, which is within the safe range (-0.5V to 5.5V) for ADC pins of the MCU. The noise caused by LCD refreshing is alse greatly suppressed so that the tap signals can be correctly detected and interpreted.

#### HRS-02: I2C communication between MCU and Trill Bar

> - The touch slider shall communicate with the MCU through I2C and provide touch position readings.
> - The touch slider shall distinguish at least 5 positions distributed along the slider’s length.

**Data Analyzer images**:
![Trill Bar init](image/README/HRS-2_Trill_Bar_init.png)
![Trill Bar update rate](image/README/HRS-2_Trill_Bar_update_rate.png)
![Trill Bar 0xFF](image/README/HRS-2_Trill_Bar_0xFF.png)
![Trill Bar read](image/README/HRS-2_Trill_Bar_read.png)
![Trill Bar region](image/README/HRS-2_Trill_Bar_region.png)

**Results**: In the data analyzer images, we can see that the I2C initialization data stream, the approximate 15 ms update interval, 0xFF return value when the trill bar is not touched, and the valid read when it is touched all match the manual provided by the manufaturer. Also, the standalone test image shows that the trill bar reads are splitted into five regions and can be correctly interpretted into commands.

#### HRS-03: Button voltage levels

> - A push button shall connect to an MCU GPIO input and provide distinct logic levels when pressed and released.
> - The input shall have a defined idle state using a pull-up or pull-down resistor.

Oscilloscope image:
![Button voltage levels](image/README/Button_voltage_levels.jpg)

**Results:** The button is set up as active low. When in idle state, the MCU GPIO pin is pulled up to a stable 5.17V by an internal pull-up resistor. When pressed, it is connected to ground, giving a stable -300mV. The two distinct logic levels are clearly shown.

#### HRS-04: LCD display and SPI communication

> - A 1.8-inch TFT LCD shall communicate with the MCU through SPI.
> - The display shall provide enough space to show at least 20 characters of a track title, playback state, and a master volume value from 0% to 100%.

**LCD image**:
![LCD display image](image/README/LCD_display_image.jpg)

**Results:** LCD successfully communicates with MCU through SPI. The screen correctly shows the state, volume, track title, and progress bar in their own designated space. The refresh happens with a fixed interval, and the erase/redraw are all correct without false overlaying or ghosting.

#### HRS-05: RGB backlight panel PWM control

> - The RGB backlight panel shall have three independently controlled R / G / B through MOSFET circuits.
> - Each channel shall support PWM brightness control.

**Data analyzer image**:
![LED PWM 1](image/README/LED_PWM_1.png)
![LED PWM 2](image/README/LED_PWM_2.png)

**Results:** The three channels represent R, G, and B lights respectively. The PWM control is working correctly, and we can see different duty ratios throughout the whole color changing process. Due to fast PWM characteristics, there will be a very short high value period (about 5us) even when the expected duty is 0%, but the outcome makes no difference to human eye. PWM for R light uses a different strategy (overflow interrupt and OCRnA compare interrupt), which can achieve actual 0% duty.

#### HRS-06: USB-UART Communication Interface

> A USB-UART bridge shall provide bidirectional communication between the MCU and the PC.

**Logic analyzer result**:
![bi-direction msg](image/README/HRS-6_msg.png)
![baud rate](image/README/HRS-6_baud.png)

**Result**: Channel 0 is connected to PD0 (RXD0) and Channel 1 to PD1 (TXD0), with the UART configured at 9600 baud. The logic analyzer capture shows the MCU transmitting the command `PM\n` (`0x50 0x4D 0x0A`) to the PC. Followed by the PC replying with `ACK\n` (`0x06 0x0A`). A single bit measures 104.01 µs, matching the expected bit time of 1 / 9600 ≈ 104.17 µs. This confirms bidirectional communication between the MCU and the PC through UART.

### Requirement status:

Completed: HRS-01, HRS-02, HRS-03, HRS-04, HRS-05, HRS-06, SRS-01, SRS-02, SRS-03, SRS-04, SRS-05, SRS-06, SRS-07.

### Riskest part:

- The 3D-printed case may not fit the current component we have. We could need more time to adjust the model.
- The virbration sensor reading may have difference between different table. Currently it shows good performance for different lab table and our apartment table.

## Final Report

Don't forget to make the GitHub pages public website!
If you’ve never made a GitHub pages website before, you can follow this webpage (though, substitute your final project repository for the GitHub username one in the quickstart guide):  [https://docs.github.com/en/pages/quickstart](https://docs.github.com/en/pages/quickstart)

### 1. Video
Final demo video: [Video Url](https://drive.google.com/file/d/1G3D-XIOnKnF8n4JeLExFQZLic7tjN8qV/view?usp=sharing)

### 2. Images
Front:
![Outside 1](image/README/project_out.jpg)
Under:
![Outside 2](image/README/project_under.jpg)
Inside:
![Inside 1](image/README/project_inside_far.jpg)
![Inside 2](image/README/project_inside_close.jpg)

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results

##### SRS-01: Tap Gesture Recognition

**Description**:

> - The MCU shall recognize single, double, and triple taps as play/pause, next track, and previous track commands respectively.
> - Recognition accuracy shall be ≥ 90% across 30 trials (10 per gesture).

**Validation Outcome**: Confirmed

**Test video**: [30 trials video URL](https://drive.google.com/file/d/1p2_iLsscSIE0S2u560XtJjck-LpJOuiw/view?usp=sharing)

**Terminal output**:

![30 trials terminal image](image/README/30_trials.png)

**Test result**:

|     Gesture     |    Command    | Expected Output |    Trials    |   Correct   |    Accuracy    |
| :-------------: | :------------: | :-------------: | :----------: | :----------: | :-------------: |
|   Single tap   |  Play / Pause  | `PM` / `RM` |      10      |      10      |      100%      |
|   Double tap   |   Next track   |     `NT`     |      10      |      10      |      100%      |
|   Triple tap   | Previous track |     `PT`     |      10      |      9      |       90%       |
| **Total** |                |                | **30** | **29** | **96.7%** |

**Result:** Overall accuracy is 96.7%, which meets the ≥ 90% requirement. The only error was the first triple-tap trial, which was misrecognized as a double tap (`NT`).

##### SRS-02: Send command after gesture complet

**Description**:

> The MCU shall wait until the tap gesture is complete before sending the command.

**Validation Outcome**: Confirmed

**Test video**: [SRS-2](https://drive.google.com/file/d/1cXrRoVeLWK4IwGyF6xIV0Vd_43N7hkF7/view?usp=sharing)

**Result**: The MCU shall send a control command to the PC only after tap input has stopped, indicating that the gesture is complete. if the tap input does not match any defined gesture, no command shall be sent.

##### SRS-03: Tap detection toggle

**Description**:

> Each press of the push button shall toggle tap detection on or off.
> When tap detection is disabled, the MCU shall discard any tap gesture input and send no new tap related commands. Slider control should not be affected.

**Validation Outcome**: Confirmed

**Test video**: [SRS-3](https://drive.google.com/file/d/1d9NAO07gPxoVNq9vEYiohR6VwxJd1lqD/view?usp=sharing)

**Result**: When the button is pressed, the MCU enables/disables the tap detection and displays the current state on the LCD, while volumn control is always enabled. It has been comfirmed in the video that tapping signal is not processed during tap-off mode, and sliding gestures on the trill bar can be correctly interpretted into volumn change.

##### SRS-04: Slider volume control

**Description**:

> The system shall adjust the computer’s current master volume based on the direction and distance of a slide gesture. (1 slide length should increase / decrease 5% of current master volume, 2 slide length should increase / decrease 10% of current master volume). When slide for 2 slide length, the MCU shall only send increase / decrease 10% command.

**Validation Outcome**: Confirmed

**Test video 1**: [SRS-4-1](https://drive.google.com/file/d/1SD6fwOX5AxNSzYHBFcVWZaAX4dsuxo7X/view?usp=sharing), [SRS-4-2](https://drive.google.com/file/d/1OL7Tx6w3TGXehmMnunnh7sPHliLRI2LT/view?usp=sharing)

**Result**: In the trill bar standalone test videos, we can see that the trill bar returns position values ranging from 0 to 3200. The raw data can be correctly interpretted into region number (0 to 4) and eventually be turned into volumn change commands (+/- 5% for one region difference for start/release positions, and +/- 10% for two). Such command updates are polled at a fixed interval in the main loop, and the result of which can be seen in SRS-3 test video.

##### SRS-05: PC Command Handling and Acknowledgment

**Description**:

> The PC script shall receive messages from the MCU and, upon receiving a complete and valid message, perform the corresponding media or volume action and return an acknowledgment to the MCU.

**Validation Outcome**: Confirmed

**Test video**: [SRS-5](https://drive.google.com/file/d/1yxcEPY5eTL4ye9PKpiAyzfgmBPhBOe3U/view?usp=sharing)

**Ternimal Output**:
 ![SRS5](image/README/SRS5.png)

**Result**: The test video shows that the PC script receives each complete message from the MCU, performs the corresponding media or volume action, and replies with `ACK` to the MCU.

##### SRS-06: Track Information Reporting

**Description**:

> The PC script shall read the current track title, playback state, and actual master volume, and report them to the MCU at least once per second. If track information is unavailable, the LCD shall display "Unavailable" instead of the previous valid title.

**Validation Outcome**: Confirmed

**Test video**: [SRS-6](https://drive.google.com/file/d/1PeFYZqSspx_NkadQuedGsyp01iYAlijI/view?usp=sharing)

**Result**: In the test, the LCD connected to the MCU can clearly show the track title, state, and current progression. When the track tile is unavailble, it will show on the LCD as "Unavailable".

##### SRS-07: Acknowledgment Feedback through RGB Backlight

**Description**:

> The RGB backlight shall flash within 100 ms after the MCU receives a valid acknowledgment from the PC. Detecting an input or sending a command alone shall not trigger an LED flash.

**Validation Outcome**: Confirmed

**Logic analyzer result**:
![zoomo out](image/README/SRS-7_out.png)
![zoom in](image/README/SRS-7_in.png)

**Result**:  Channel 0 is connected to PD0 (RXD0), the MCU's UART receive pin, and Channel 1 is connected to PD5, which controls the red LED channel (the first color in the flash sequence). The logic analyzer shows that the delay between the end of the `ACK` and the LED turning on is approximately 20.7 µs, well within the 100 ms requirement.

#### 3.2 Hardware Requirements Specification (HRS) Results

##### HRS-01: Piezo sensor input regulation

**Description**:

> - The piezoelectric sensor shall include input protection and signal conditioning.
> - The voltage at the MCU ADC input shall remain between min/max ADC input voltage.

**Validation Outcome**: Confirmed

**Circuit Diagram**:
![Piezoelectric sensor circuit diagram](image/README/Piezo_sensor_circuit.png)

**Oscilloscope image**:
![Piezoelectric sensor input voltage, multiple taps with filtered noise](image/README/Piezo_sensor_taps.jpg)

**Result:** With multiple taps, the input voltage of the piezoelectric sensor ranges from -330mV to 630mV, which is within the safe range (-0.5V to 5.5V) for ADC pins of the MCU. The noise caused by LCD refreshing is alse greatly suppressed so that the tap signals can be correctly detected and interpreted.

##### HRS-02: I2C communication between MCU and Trill Bar

**Description**:

> - The touch slider shall communicate with the MCU through I2C and provide touch position readings.
> - The touch slider shall distinguish at least 5 positions distributed along the slider’s length.

**Validation Outcome**: Confirmed

**Data Analyzer images**:
![Trill Bar init](image/README/HRS-2_Trill_Bar_init.png)
![Trill Bar update rate](image/README/HRS-2_Trill_Bar_update_rate.png)
![Trill Bar 0xFF](image/README/HRS-2_Trill_Bar_0xFF.png)
![Trill Bar read](image/README/HRS-2_Trill_Bar_read.png)
![Trill Bar region](image/README/HRS-2_Trill_Bar_region.png)

**Results**: In the data analyzer images, we can see that the I2C initialization data stream, the approximate 15 ms update interval, 0xFF return value when the trill bar is not touched, and the valid read when it is touched all match the manual provided by the manufaturer. Also, the standalone test image shows that the trill bar reads are splitted into five regions and can be correctly interpretted into commands.

##### HRS-03: Button voltage levels

**Description**:

> - A push button shall connect to an MCU GPIO input and provide distinct logic levels when pressed and released.
> - The input shall have a defined idle state using a pull-up or pull-down resistor.

**Validation Outcome**: Confirmed

Oscilloscope image:
![Button voltage levels](image/README/Button_voltage_levels.jpg)

**Results:** The button is set up as active low. When in idle state, the MCU GPIO pin is pulled up to a stable 5.17V by an internal pull-up resistor. When pressed, it is connected to ground, giving a stable -300mV. The two distinct logic levels are clearly shown.

##### HRS-04: LCD display and SPI communication

**Description**:

> - A 1.8-inch TFT LCD shall communicate with the MCU through SPI.
> - The display shall provide enough space to show at least 20 characters of a track title, playback state, and a master volume value from 0% to 100%.

**Validation Outcome**: Confirmed

**LCD image**:
![LCD display image](image/README/LCD_display_image.jpg)

**Results:** LCD successfully communicates with MCU through SPI. The screen correctly shows the state, volume, track title, and progress bar in their own designated space. The refresh happens with a fixed interval, and the erase/redraw are all correct without false overlaying or ghosting.

##### HRS-05: RGB backlight panel PWM control

**Description**:

> - The RGB backlight panel shall have three independently controlled R / G / B through MOSFET circuits.
> - Each channel shall support PWM brightness control.

**Validation Outcome**: Confirmed

**Data analyzer image**:
![LED PWM 1](image/README/LED_PWM_1.png)
![LED PWM 2](image/README/LED_PWM_2.png)

**Results:** The three channels represent R, G, and B lights respectively. The PWM control is working correctly, and we can see different duty ratios throughout the whole color changing process. Due to fast PWM characteristics, there will be a very short high value period (about 5us) even when the expected duty is 0%, but the outcome makes no difference to human eye. PWM for R light uses a different strategy (overflow interrupt and OCRnA compare interrupt), which can achieve actual 0% duty.

##### HRS-06: USB-UART Communication Interface

**Description**:

> A USB-UART bridge shall provide bidirectional communication between the MCU and the PC.

**Validation Outcome**: Confirmed

**Logic analyzer result**:
![bi-direction msg](image/README/HRS-6_msg.png)
![baud rate](image/README/HRS-6_baud.png)

**Result**: Channel 0 is connected to PD0 (RXD0) and Channel 1 to PD1 (TXD0), with the UART configured at 9600 baud. The logic analyzer capture shows the MCU transmitting the command `PM\n` (`0x50 0x4D 0x0A`) to the PC. Followed by the PC replying with `ACK\n` (`0x06 0x0A`). A single bit measures 104.01 µs, matching the expected bit time of 1 / 9600 ≈ 104.17 µs. This confirms bidirectional communication between the MCU and the PC through UART.                                                                                       |                                                                                                                         |

### 4. Conclusion

**What did you learn from it?**

This project includes most of the topics in the class, which helps us to have a better understanding of the class contend. We also have a opportunity to develop our own driver for a I2C device. Using bi-directional UART communication between the MCU and the PC also let us go deeper into sending and receiving UART messages, such as designing our own message format and making sure the MCU only reacts to complete and valid messages.

**What went well?**

Tap detection worked better than we expected. A simple threshold method with a noise filter circuit reached 96.7% accuracy over 30 trials.

**What accomplishments are you proud of?**

We are most proud of the overall product design. Our first plan was to mount the piezo sensor under the table. We found this made the controller hard to install and awkward to use, because it was tied to one table. So we redesigned the whole thing to fit every part into one small, light box. The piezo sensor is built into the bottom of the box and picks up taps through the desk. Now the controller can sit on any desk and plug into a computer, ready to use. The RGB LED panel sits under the touch bar, so the light feedback shows up right where the user touches, and the controller feels like one piece. For the tap disable button, we used a mechanical keyboard switch and keycap, so it has the same feel as a real keyboard. The pink keycap also makes it easy to spot.

**What did you learn/gain from this experience?**

The most difficult part of this project was integration. Each part worked well when tested alone, but as we added more components, the main logic became more complex and much harder to debug. We learned that writing the code in a modular style makes this much easier. We could test each part separately and find problems faster when something went wrong.

**Did you have to change your approach?**

- At first, the PC sent the letter `A` as the acknowledgment. A song title can also contain `A`, which flashed the backlight by mistake. We changed it to the ASCII ACK character (`0x06`), which helps with the consistancy of the backlight flash.
- We first checked the button and UART in the main loop every 20 ms. We moved them to interrupts, so inputs respond faster and the main loop has more time to draw the LCD.
- The LCD uses Timer 1 output pins, which the red channel could not use hardware PWM. Instead, we used Timer 1 interrupts to generate PWM in software on another pin.
- Initially, we thought the vibration sensor will produce a larger sensing voltage. But in our testing, the actual sensing voltage is significantly smaller. We have to shift ADC's reference voltage from AVcc to 1.1 V.

**What could have been done differently?**

We think insteaed of setting a threshold for tap detection, we could do more sampling on different surface and come up a detection range. This detection range could largely aviod heavy vibration that is not from user tap.

**Did you encounter obstacles that you didn't anticipate?**

- Some parts, like the RGB backlight and the Trill Bar, arrived late, which we had to build and test them in a short time.
- On the PC side, the volume library (pycaw) and the Windows media library (winrt) did not work together at first. We had to change a COM threading setting (`sys.coinit_flags = 0`) to run them in the same script.
- The vibration sensor output significantly lower sensing voltage as we expected.

**What could be the next step for this project?**

We would make the controller more compact by replacing the breadboard with a custom PCB. Shorter traces on a PCB would also help reduce noise on the piezo input. we can also find more accuray vibration sensor for better tap sensing.

## References

1. Microchip Technology Inc., *ATmega328PB: AVR® Microcontroller with Core Independent Peripherals and PicoPower® Technology*, Datasheet DS40001906C, 2018.
2. Augmented Instruments Ltd. (Bela), *Trill Capacitive Touch Sensors Datasheet*, Datasheet Version 1.0, 2023.
3. Luckylight Electronics Co., *KWB-R8445-1RGB 84mm×45mm RGB Full Color Backlight Technical Data Sheet*, Spec No. S-KWB-R8445-GKHZ, Version 1, 2025.
