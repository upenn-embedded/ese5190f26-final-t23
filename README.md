# Final Project

**Team Number: ** 23

**Team Name:** Desk Music Controller

| Team Member Name | Email Address                |
| ---------------- | ---------------------------- |
| Luke Gao         | gao25@engineering.upenn.edu  |
| Liyan Luo        | ll0@engineering.upenn.edu    |
| Chi Zhang        | zc1207@engineering.upenn.edu |

**GitHub Repository URL:** [Repository URL](https://github.com/upenn-embedded/ese5190f26-final-t23)

**GitHub Pages Website URL:** [for final submission]*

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
| HRS-01 | The piezoelectric sensor shall include input protection and signal conditioning. The voltage at the MCU’s ADC input shall remain between ground and the ADC reference voltage.                                  |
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

### Current state of project

### Next week's plan

## MVP Demo

## Final Report

Don't forget to make the GitHub pages public website!
If you’ve never made a GitHub pages website before, you can follow this webpage (though, substitute your final project repository for the GitHub username one in the quickstart guide):  [https://docs.github.com/en/pages/quickstart](https://docs.github.com/en/pages/quickstart)

### 1. Video

### 2. Images

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results

| ID     | Description                                                                                               | Validation Outcome                                                                          |
| ------ | --------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------- |
| SRS-01 | The IMU 3-axis acceleration will be measured with 16-bit depth every 100 milliseconds +/-10 milliseconds. | Confirmed, logged output from the MCU is saved to "validation" folder in GitHub repository. |

#### 3.2 Hardware Requirements Specification (HRS) Results

| ID     | Description                                                                                                                        | Validation Outcome                                                                                                      |
| ------ | ---------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | A distance sensor shall be used for obstacle detection. The sensor shall detect obstacles at a maximum distance of at least 10 cm. | Confirmed, sensed obstacles up to 15cm. Video in "validation" folder, shows tape measure and logged output to terminal. |
|        |                                                                                                                                    |                                                                                                                         |

### 4. Conclusion

## References
