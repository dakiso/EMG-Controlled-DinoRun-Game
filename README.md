



# 🦖 EMG-Controlled Dino Game

A rehabilitation training system that combines **Arduino + EMG sensor** with **Unity** to control the Chrome Dino game using muscle signals.

## 🎯 Project Purpose

### Why This Project?

- **Combine HW & SW** - Integrate real-time EMG signals with Unity gameplay
- **Make Rehab Fun** - Transform muscle training into an engaging game
- **Train Muscle Control** - Practice controlled muscle contractions
- **Provide Biofeedback** - Visualize muscle activity through game actions

### What Problem Does It Solve?

Traditional rehabilitation exercises are monotonous. This system makes training engaging by turning muscle contractions into game actions, encouraging repeated practice through play.

## ✨ Features

- **Real-time EMG Control** - Jump by contracting muscles
- **Adjustable Sensitivity** - Calibrate to individual muscle strength
- **Jump Force Control** (Planned) - Scale jump height with muscle activation
- **Score Tracking** - Monitor performance and improvement

## 🛠️ Requirements

### Hardware

- EMG Sensor (MyoWare or similar)
- Arduino (Uno/Nano/Mega)
- 3 Electrodes per sensor
- USB cable

### Software

- Unity (2020.3+)
- Arduino IDE
- Dino Game 2D package

~~~bash
# Dino Game (2D)

> The Dinosaur Game is a browser game developed by Google and built into the Google Chrome web browser. The player guides a pixelated Tyrannosaurus rex across a side-scrolling landscape, avoiding obstacles to achieve a higher score. The game was created by members of the Chrome UX team in 2014.

- **Topics**: Side Scrolling, Infinite Generation, Hiscores
- **Version**: Unity 2021.3 (LTS)
- [**Download**](https://github.com/zigurous/unity-dino-game-tutorial/archive/refs/heads/main.zip)
- [**Watch Video**](https://youtu.be/UPvW8kYqxZk)
~~~

## 🚀 Quick Start

### 1. Hardware Setup

~~~bash
[Electrodes] → [EMG Sensor] → [Arduino] → [USB] → [Computer]
~~~


### 2. Arduino Setup

- Open `EMGReader3.ino` in Arduino IDE
- Upload to Arduino
- Open Serial Monitor to verify signals

### 3. Calibration (Critical!)

Without proper calibration, dinosaur won't jump correctly.

**Find Port Name:**

- Check Arduino IDE for COM port (e.g., "COM3")

**Measure Baseline:**

- Relax muscles → note baseline (usually 500-550)
- Max contraction → note peak (usually 800-950)

**Configure in Unity:**

- Find `ArduinoManager` → `ArduinoConnector`
- Set `PortName` to your COM port
- Set `BaseLineCali` to baseline value

### 4. Fine-Tune Parameters

| Parameter | Function | Range | Effect |
|-----------|----------|-------|--------|
| `JumpThreshold` | Min signal to jump | 100-300 | Higher = harder to jump |
| `DeadZone` | Ignore fluctuations | 30-100 | Higher = less sensitive |
| `CooldownTime` | Time between jumps | 0.3-0.8s | Prevents double jumps |

**Troubleshooting:**

- **No jumps**: Lower `JumpThreshold`
- **Too many jumps**: Increase `DeadZone` or `CooldownTime`
- **Inconsistent**: Adjust `BaseLineCali`

### 5. Play!

Press Play in Unity and contract muscles to jump!

## 🎮 Future Improvements

### Next Phase: Proportional Control

Current system uses ON/OFF control. Next phase will add:

- **Jump Height Control** - Scale jump height with muscle strength
- **Real-time Feedback** - Visualize activation levels
- **Progressive Training** - Adjust difficulty as user improves

### Planned Features

- [ ] Proportional jump control
- [ ] Multiple training modes
- [ ] Progress tracking graphs
- [ ] Multiple muscle group support

## 📊 Rehab Benefits

| Traditional | This Project |
|-------------|--------------|
| Repetitive exercises | Engaging gameplay |
| No feedback | Real-time visual feedback |
| Hard to sustain | Naturally motivating |

