# ESP32 Local Private Chat Room

A lightweight, portable, local-only chat system built **entirely using an ESP32**, utilizing its **internal RAM and storage** to store and serve chat messages. No cloud, no internet, no external modules — just the ESP32 acting as a Wi-Fi hotspot and hosting a simple chat interface.

---

## 🚀 Project Overview

This project was born out of curiosity to blend IoT with web technologies. The ESP32 creates a private Wi-Fi network that users nearby can connect to. Once connected, they can access a locally hosted chatroom through a browser.

All chat data lives in the ESP32's memory and is erased the moment the device powers off — making it lightweight, temporary, and private.

---

## ✨ Features

* 🟦 **Local-only chatroom** (No internet required)
* 📡 **ESP32 Wi-Fi hotspot mode**
* 💾 **Uses ESP32 RAM + internal storage** to store chat messages
* 🔒 **Temporary chats** (messages vanish after reboot)
* 📱 **Accessible from any device** with Wi-Fi + browser
* ⚡ **Fast, simple, minimal**

---

## 🛠️ Tech Stack

* **ESP32 Dev Module**
* **C++ (Arduino Framework)**
* **Async WebServer / HTML / JS** for frontend
* **Internal Storage (SPIFFS / RAM)** for message buffering

---

## 📁 Project Structure

```
├── esp32_chat_room.ino     # Main firmware file
```

*(Your uploaded file will be referenced as the main .ino file.)*

---

## 🔧 How It Works

1. ESP32 boots and starts a **Wi-Fi Access Point**.
2. A simple **web server** is launched.
3. Users connect to the ESP32 hotspot and visit the served page.
4. Users send/receive messages stored temporarily in ESP32 memory.
5. Power off = all messages wiped.

---

## 📡 ESP32 Hotspot Details (Default)

```
SSID: ESP32-ChatRoom
Password: 12345678
IP Address: 192.168.4.1
```

---

## ▶️ Getting Started

### 1. Install Dependencies

Ensure you have the following:

* Arduino IDE / PlatformIO
* ESP32 board package
* AsyncTCP + ESPAsyncWebServer libraries

### 2. Flash the Firmware

Upload the provided `.ino` file to your ESP32.

### 3. Connect to the Hotspot

On your phone or laptop:

* Connect to **ESP32-ChatRoom**
* Open a browser and visit `http://192.168.4.1`

You should now see the chat interface.

---

## 📸 Demo / Screenshots

*(Add screenshots or device photos here if available)*

---

## 🔮 Future Enhancements

* Optional **encryption** layer for messages
* Message persistence using SPIFFS with TTL
* Multiple chat rooms
* UI upgrades

---

## 🤝 Contributing

Feel free to open issues or submit PRs if you'd like to improve the project.

---

## 📄 License

This project is open-source under the **MIT License**.

---

## ⭐ Support

If you like this project, consider giving it a **star** on GitHub!

---

*Built using curiosity, experimentation, and a tiny ESP32.*
