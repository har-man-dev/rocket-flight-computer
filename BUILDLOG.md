# Build Log

## August 26, 2026 - Day 1: Initial Setup & Sensor Testing

### Completed
- Arduino IDE installed and configured
- CH340 driver installed for Nano recognition
- Blink sketch successfully uploaded, Nano confirmed working
- Adafruit BMP3XX library installed
- BMP388 wired to Nano via I2C (VIN, GND, SCK, SDI)

### Problem Encountered
BMP388 not detected by I2C scanner. Serial monitor returned "Could not find a valid BMP sensor."

### Troubleshooting Steps
- Verified power reaching sensor using multimeter, confirmed 5V present
- Tried second BMP388 board, same result
- Tested MPU6050 on same I2C pins, also not detected
- Determined root cause: header pins on sensor boards are press fit only, not soldered, causing unreliable signal connection on SCK and SDI lines

### Solution
Ordered soldering iron to permanently solder header pins onto all sensor boards. Code written and ready to upload once soldering is complete.

### Next Steps
- Solder header pins on BMP388 and MPU6050
- Upload BMP388 test sketch and confirm altitude readings
- Begin MPU6050 testing

## August 27, 2026 - Day 2 Afternoon: BMP388 Success

### Completed
- Soldering iron arrived, soldered header pins onto BMP388
- BMP388 successfully detected on I2C bus
- Live altitude, temperature, and pressure readings confirmed
- Reading: 122.72m altitude, 25.22C, 998.60 hPa

### Root cause confirmed
Press fit header pins were the issue. Soldering fixed it immediately.

### Next Steps
- Solder MPU6050 header pins
- Test MPU6050 independently
- Combine both sensors on same I2C bus

## August 27, 2026 - Day 2 Evening: MPU6050 & Dual Sensor Confirmation

### Completed
- Soldered header pins onto MPU6050
- MPU6050 raw data confirmed working
- I2C scanner found both sensors simultaneously
  - 0x68: MPU6050
  - 0x77: BMP388
- Both sensors operational on shared A4/A5 I2C lines
- Combined dual sensor code written and confirmed working

## August 27/28, 2026 - Day 2/3 Late Night/Early Morning: Full Flight Computer Complete

### Completed
- SD card module wired via SPI (MOSI D11, MISO D12, SCK D13, CS D10)
- Full flight computer code written and confirmed working
- Launch detection added, calibrated to threshold of 32740
- Debounce added requiring 2 consecutive readings above threshold
- Kalman filter added for smooth altitude data
- Moving average filter added for accelerometer noise reduction
- Automatic new flight file creation per launch (FLT001.csv, FLT002.csv etc.)
- Landing detection confirmed working
- Clean flight data confirmed, stable altitude readings
- All sensor data logging correctly to SD card

### Code Features
- BMP388 logs altitude, relative altitude, smoothed altitude, temperature, pressure
- MPU6050 logs raw and smoothed acceleration and gyroscope on all three axes
- Launch triggered by abs(AZ) exceeding 32740 for 2 consecutive readings
- Landing detected when smoothed altitude within 5m of base and AZ below 18000 for 10 seconds
- 30 reading base altitude average with 5 second warmup for accurate calibration

## August 28, 2026 - Day 3 Afternoon: Rocket Phase Planning & Parts Ordered

### Decisions Made
- Selected Estes The Amazon (1948) as flight vehicle, 1.64 inch body tube diameter
- Estes Alpha III Launch Set 1427 ordered for launch pad and controller
- Engine bulk pack A8-3/B4-4/B6-4 ordered, arriving September 5
- Decided against breadboard for flight unit due to vibration risk
- Decided against hot glue and zip tie approach as unreliable
- Will build permanent soldered flight unit on perfboard

### Problem Identified
- SD card module pins pre-soldered at 90 degrees, will not fit flat inside body tube
- Solution: desolder pins using AUSTOR desoldering kit arriving tomorrow, resolder flat

### Parts Ordered
- Estes The Amazon kit 1948
- Estes Alpha III Launch Set 1427 with pad and controller
- Engine bulk pack A8-3/B4-4/B6-4, 9 engines total
- ELEGOO perfboard variety pack, 5 sizes
- AUSTOR desoldering pump and solder wick kit
- 9V bare wire battery clip

### Next Steps
- Desolder and resolder SD card module pins flat
- Plan perfboard component layout to fit inside 42mm body tube
- Solder permanent flight unit on perfboard
- Build The Amazon rocket
- Integrate flight computer into rocket body tube
- Test full system on 9V battery untethered before launch
- First launch on A or B motor


## August 29, 2026 - Day 4: SD Card Module Resoldered & Packaging Decisions

### Completed
- Desoldered perpendicular pins from SD card module
- Resoldered pins flat, SD card module confirmed working with test sketch
- Decided against inside tube mounting due to space constraints
- Decided to mount electronics externally on solderable breadboards on outside of rocket tube
- Ordered solderable breadboards, wire strippers, zip ties

## September 3 – 5, 2026 - Day 5 – 7: Solderable Breadboard Build Attempt 1

### Completed
- Soldered Nano, BMP388, MPU6050, and SD card module onto first solderable breadboard
- BMP388 confirmed at I2C address 0x77
- MPU6050 confirmed at I2C address 0x68
- All SPI wires confirmed via continuity test

### Problems Encountered
- SD card module failed to initialize, root cause not fully identified
- Arduino Nano fried during troubleshooting with multimeter while circuit was powered
- Desoldering tools insufficient to remove Nano cleanly

### Decision
- Scrapped first solderable breadboard
- Starting fresh on second solderable breadboard
- Using perpendicular SD card module to avoid reorientation issues
- Building one component at a time, testing each before proceeding

### Lessons Learned
- Never probe with multimeter while circuit is powered
- Test each component individually before combining
- Desoldering a Nano from solderable breadboard is extremely difficult with basic tools

### Next Steps
- Rebuild on second solderable breadboard
- Test SD card module first before adding sensors
- Build The Amazon rocket
- Mount electronics externally on rocket tube with ballast for balance

## September 10, 2026 - Day 8: Flight Computer Complete

### Completed
- Rebuilt flight computer successfully on second solderable breadboard
- Lost second Nano to solder bridge, third Nano build succeeded
- BMP388, MPU6050, and SD card all confirmed working on permanent soldered board
- Flight data logged and verified, clean altitude and sensor readings confirmed
- Engines arrived
- Soldered board photo uploaded to repo
- README updated to reflect Phase 2 complete
- Full system tested untethered on 9V battery, confirmed working
- Clean flight data logged without USB connection

### Next Steps
- Build Estes The Amazon rocket
- Mount flight computer externally on rocket tube
- First launch on A8-3 motor

## September 15, 2026 - Phase 4 Update: Launch Pending

### Decision
- External mounting on Estes The Amazon not viable due to weight constraints
- Electronics package approximately 90-95g exceeds motor lift capacity for small Estes rockets
- Decision to defer instrumented launch until custom payload rocket is built
- Flight computer electronics and code fully complete and functional

### Next Steps
- Build custom payload rocket with proper payload bay sized for flight computer
- Potentially through UW rocketry club or independent build next year
- Begin new project

## September 18, 2026 - Bench Test and Launch Detection Bug

### Completed
- Ran a hand lift bench test (FLT008.csv) since the electronics were too heavy to fly

### Problem Encountered
Noise in the first couple of MPU6050 readings after sensor initialization was large enough to falsely trigger launch detection before any real motion

### Solution
- Added a settling period after MPU initialization
- Calibrated launch and landing thresholds against a measured resting baseline instead of hardcoded values
- Verified with a second test (FLT010.csv): system waited for real motion, printed LAUNCHED only on actual motion, and printed LANDED after a sustained ten second rest

## December 20, 2026 - Weight Problem and Switch Plan

### Decision
- The electronics package (about 90-95 g) is too heavy for the rockets I can fly
- Designing a PCB alone would barely fix the weight problem, so I ordered lighter parts first
- Plan: test the lighter build, then make the PCB

## December 22, 2026 - Switched to Raspberry Pi Pico

### Completed
- Replaced the Arduino Nano with a Raspberry Pi Pico (clone board)
- Powered from an EEMB 320 mAh 1S LiPo through a Schottky diode into VSYS
- BMP388, MPU6050, and SD module all working on the Pico on a breadboard
- Ported the sketch and confirmed logging

### Problem Encountered
Battery powered shake test on the breadboard failed because the battery cables kept coming loose

### Decision
- Restart the PCB design now instead of waiting
- Revision 1: a carrier board with the Pico, sensor boards, and SD module soldered on
- Revision 2 (later): put the sensor chips directly on the board

## December 31, 2026 - PCB Revision 1 Designed and Ordered

### Completed
- Designed revision 1 in KiCad: a two layer carrier board, about 24 mm by 125 mm
- Headers for the SD module, MPU6050, and BMP388, with LiPo power through a connector and Schottky diode into VSYS
- DRC: 0 unconnected pads, 0 footprint errors, 2 silkscreen warnings at the board edge
- ERC: only unused-pin and power-flag notes
- Uploaded the KiCad project, Gerber files, and screenshots to /pcb
- Ordered 5 prototype boards from PCBWay

### Next Steps
- Verify header pin order against the physical modules before assembly
- Check battery connector polarity before first power up
- Assemble, test, and weigh the board
- Fly it in a rocket that fits it

### Project Status
- Phase 1: Electronics prototyping and testing - COMPLETE
- Phase 2: Flight unit soldered on solderable breadboard - COMPLETE
- Phase 3: Rocket build complete, too heavy to fly - COMPLETE
- Phase 4: Moved to Raspberry Pi Pico and LiPo battery to cut weight - COMPLETE
- Phase 5: PCB designed in KiCad and ordered - COMPLETE
- Phase 6: Build and test the PCB, then instrumented flight - PENDING


