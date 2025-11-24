#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <vector>

WebServer server(80);
std::vector<String> chatLog;
const char* chatFile = "/chat.log";
const char* adminPassword = "itsme";

const int LED_PIN = 2;
const int LED_BLINK_DURATION = 300;

struct Message {
  String timestamp;
  String username;
  String content;
};

void loadChat() {
  if (!LittleFS.exists(chatFile)) return;
  File f = LittleFS.open(chatFile, "r");
  chatLog.clear();
  while (f.available() && chatLog.size() < 1000) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) chatLog.push_back(line);
  }
  f.close();
  Serial.println("Loaded " + String(chatLog.size()) + " messages");
}

void saveChat() {
  File f = LittleFS.open(chatFile, "w");
  if (f) {
    for (const auto& m : chatLog) {
      f.println(m);
    }
    f.close();
    Serial.println("Saved " + String(chatLog.size()) + " messages");
  }
}

void clearChat() {
  chatLog.clear();
  if (LittleFS.exists(chatFile)) {
    LittleFS.remove(chatFile);
  }
  Serial.println("Chat cleared");
}

String sanitizeHTML(String input) {
  input.replace("&", "&amp;");
  input.replace("<", "&lt;");
  input.replace(">", "&gt;");
  input.replace("\"", "&quot;");
  input.replace("'", "&#39;");
  return input;
}

String getCurrentTime() {
  unsigned long ms = millis();
  unsigned long seconds = ms / 1000;
  unsigned long minutes = seconds / 60;
  unsigned long hours = minutes / 60;
  
  return String(hours % 24) + ":" + 
         (minutes % 60 < 10 ? "0" : "") + String(minutes % 60) + ":" + 
         (seconds % 60 < 10 ? "0" : "") + String(seconds % 60);
}

void blinkLED() {
  digitalWrite(LED_PIN, HIGH);
  delay(LED_BLINK_DURATION);
  digitalWrite(LED_PIN, LOW);
}

const char chat_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Anonymous Chat</title>
  <style>
    * {
      margin: 0;
      padding: 0;
      box-sizing: border-box;
    }
    
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      background: #0a0a0a;
      height: 100vh;
      display: flex;
      justify-content: center;
      align-items: center;
      padding: 10px;
      color: #e0e0e0;
    }
    
    .chat-container {
      width: 100%;
      max-width: 600px;
      height: 95vh;
      max-height: 800px;
      background: #1a1a1a;
      border-radius: 8px;
      border: 1px solid #333;
      display: flex;
      flex-direction: column;
      overflow: hidden;
      box-shadow: 0 8px 32px rgba(0,0,0,0.5);
    }
    
    .header {
      background: #141414;
      border-bottom: 1px solid #333;
      padding: 20px;
      text-align: center;
    }
    
    .header h1 {
      font-size: 18px;
      font-weight: 500;
      color: #888;
      letter-spacing: 2px;
      text-transform: uppercase;
    }
    
    .status {
      font-size: 11px;
      color: #555;
      margin-top: 5px;
    }
    
    .status.online {
      color: #4CAF50;
    }
    
    #messages {
      flex: 1;
      padding: 20px;
      overflow-y: auto;
      background: #0f0f0f;
      scroll-behavior: smooth;
    }
    
    #messages::-webkit-scrollbar {
      width: 8px;
    }
    
    #messages::-webkit-scrollbar-track {
      background: #1a1a1a;
    }
    
    #messages::-webkit-scrollbar-thumb {
      background: #333;
      border-radius: 4px;
    }
    
    #messages::-webkit-scrollbar-thumb:hover {
      background: #444;
    }
    
    .message {
      background: #1a1a1a;
      border: 1px solid #2a2a2a;
      padding: 14px 16px;
      margin-bottom: 12px;
      border-radius: 6px;
      animation: fadeIn 0.3s ease;
      transition: border-color 0.2s;
    }
    
    .message:hover {
      border-color: #3a3a3a;
    }
    
    @keyframes fadeIn {
      from { opacity: 0; transform: translateY(10px); }
      to { opacity: 1; transform: translateY(0); }
    }
    
    .message-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-bottom: 8px;
      font-size: 12px;
    }
    
    .username {
      color: #888;
      font-weight: 600;
      font-family: 'Courier New', monospace;
    }
    
    .timestamp {
      color: #555;
      font-size: 11px;
    }
    
    .message-text {
      color: #e0e0e0;
      font-size: 14px;
      line-height: 1.5;
      word-wrap: break-word;
    }
    
    .input-area {
      padding: 20px;
      background: #141414;
      border-top: 1px solid #333;
    }
    
    .input-row {
      display: flex;
      gap: 10px;
      margin-bottom: 12px;
    }
    
    #name {
      width: 140px;
      padding: 12px 14px;
      background: #1a1a1a;
      border: 1px solid #333;
      border-radius: 4px;
      font-size: 13px;
      color: #e0e0e0;
      outline: none;
      transition: border-color 0.2s;
      font-family: 'Courier New', monospace;
    }
    
    #msg {
      flex: 1;
      padding: 12px 14px;
      background: #1a1a1a;
      border: 1px solid #333;
      border-radius: 4px;
      font-size: 14px;
      color: #e0e0e0;
      outline: none;
      transition: border-color 0.2s;
      resize: none;
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      min-height: 44px;
    }
    
    #name:focus, #msg:focus {
      border-color: #555;
      background: #222;
    }
    
    #sendBtn {
      width: 100%;
      padding: 14px;
      background: #2a2a2a;
      border: 1px solid #3a3a3a;
      border-radius: 4px;
      font-size: 14px;
      font-weight: 600;
      color: #e0e0e0;
      cursor: pointer;
      transition: all 0.2s;
      text-transform: uppercase;
      letter-spacing: 1px;
    }
    
    #sendBtn:hover {
      background: #333;
      border-color: #444;
    }
    
    #sendBtn:active {
      transform: scale(0.98);
    }
    
    .empty-state {
      text-align: center;
      color: #555;
      padding: 60px 20px;
      font-size: 13px;
      letter-spacing: 1px;
    }
    
    .admin-link {
      position: fixed;
      bottom: 20px;
      right: 20px;
      padding: 10px 15px;
      background: #1a1a1a;
      border: 1px solid #333;
      border-radius: 4px;
      color: #666;
      text-decoration: none;
      font-size: 11px;
      transition: all 0.2s;
      opacity: 0.5;
    }
    
    .admin-link:hover {
      opacity: 1;
      border-color: #444;
      color: #888;
    }
    
    @media (max-width: 500px) {
      .chat-container {
        border-radius: 0;
        height: 100vh;
        max-height: 100vh;
        border: none;
      }
      
      #name {
        width: 110px;
        font-size: 12px;
      }
      
      .admin-link {
        bottom: 10px;
        right: 10px;
      }
    }
  </style>
</head>
<body>
  <div class="chat-container">
    <div class="header">
      <h1>Anonymous Chat</h1>
      <div class="status online" id="status">● Connected</div>
    </div>
    
    <div id="messages">
      <div class="empty-state">No messages yet</div>
    </div>
    
    <div class="input-area">
      <div class="input-row">
        <input type="text" id="name" placeholder="Anonymous" maxlength="20" value="Anonymous">
        <textarea id="msg" placeholder="Type message..." rows="1"></textarea>
      </div>
      <button id="sendBtn">Send Message</button>
    </div>
  </div>
  
  <a href="/admin" class="admin-link">Admin</a>

  <script>
    const msgBox = document.getElementById('messages');
    const nameInput = document.getElementById('name');
    const msgInput = document.getElementById('msg');
    const sendBtn = document.getElementById('sendBtn');
    const statusEl = document.getElementById('status');
    let lastMessageCount = 0;

    msgInput.addEventListener('input', function() {
      this.style.height = 'auto';
      this.style.height = Math.min(this.scrollHeight, 120) + 'px';
    });

    function loadMessages() {
      fetch('/chat')
        .then(r => {
          if (!r.ok) throw new Error('Network error');
          return r.text();
        })
        .then(html => {
          if (html.trim()) {
            const newCount = (html.match(/<div class='message'>/g) || []).length;
            msgBox.innerHTML = html;
            if (newCount > lastMessageCount) {
              msgBox.scrollTop = msgBox.scrollHeight;
            }
            lastMessageCount = newCount;
          }
          statusEl.textContent = '● Connected';
          statusEl.classList.add('online');
        })
        .catch(() => {
          statusEl.textContent = '● Disconnected';
          statusEl.classList.remove('online');
        });
    }

    function sendMessage() {
      const name = nameInput.value.trim() || 'Anonymous';
      const msg = msgInput.value.trim();
      
      if (!msg) return;
      
      const payload = JSON.stringify({
        username: name,
        message: msg
      });
      
      sendBtn.disabled = true;
      sendBtn.textContent = 'Sending...';
      
      fetch('/send', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: payload
      })
      .then(r => {
        if (r.ok) {
          msgInput.value = '';
          msgInput.style.height = 'auto';
          loadMessages();
        }
      })
      .finally(() => {
        sendBtn.disabled = false;
        sendBtn.textContent = 'Send Message';
      });
    }

    sendBtn.onclick = sendMessage;
    
    msgInput.addEventListener('keydown', (e) => {
      if (e.key === 'Enter' && !e.shiftKey) {
        e.preventDefault();
        sendMessage();
      }
    });

    setInterval(loadMessages, 2000);
    loadMessages();
  </script>
</body>
</html>
)rawliteral";

const char admin_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Admin Panel</title>
  <style>
    * {
      margin: 0;
      padding: 0;
      box-sizing: border-box;
    }
    
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      background: #0a0a0a;
      min-height: 100vh;
      display: flex;
      justify-content: center;
      align-items: center;
      padding: 20px;
      color: #e0e0e0;
    }
    
    .admin-container {
      width: 100%;
      max-width: 500px;
      background: #1a1a1a;
      border-radius: 8px;
      border: 1px solid #333;
      overflow: hidden;
      box-shadow: 0 8px 32px rgba(0,0,0,0.5);
    }
    
    .header {
      background: #141414;
      border-bottom: 1px solid #333;
      padding: 30px;
      text-align: center;
    }
    
    .header h1 {
      font-size: 20px;
      font-weight: 500;
      color: #888;
      letter-spacing: 2px;
      text-transform: uppercase;
      margin-bottom: 8px;
    }
    
    .header p {
      font-size: 12px;
      color: #555;
    }
    
    .content {
      padding: 40px;
    }
    
    .login-form, .admin-panel {
      display: none;
    }
    
    .login-form.active, .admin-panel.active {
      display: block;
    }
    
    .form-group {
      margin-bottom: 20px;
    }
    
    label {
      display: block;
      margin-bottom: 8px;
      font-size: 12px;
      color: #888;
      text-transform: uppercase;
      letter-spacing: 1px;
    }
    
    input[type="password"] {
      width: 100%;
      padding: 14px;
      background: #0f0f0f;
      border: 1px solid #333;
      border-radius: 4px;
      font-size: 14px;
      color: #e0e0e0;
      outline: none;
      transition: border-color 0.2s;
      font-family: 'Courier New', monospace;
    }
    
    input[type="password"]:focus {
      border-color: #555;
    }
    
    button {
      width: 100%;
      padding: 14px;
      background: #2a2a2a;
      border: 1px solid #3a3a3a;
      border-radius: 4px;
      font-size: 13px;
      font-weight: 600;
      color: #e0e0e0;
      cursor: pointer;
      transition: all 0.2s;
      text-transform: uppercase;
      letter-spacing: 1px;
      margin-bottom: 10px;
    }
    
    button:hover {
      background: #333;
      border-color: #444;
    }
    
    button:active {
      transform: scale(0.98);
    }
    
    .danger-btn {
      background: #3a1a1a;
      border-color: #5a2a2a;
    }
    
    .danger-btn:hover {
      background: #4a2020;
      border-color: #6a3030;
    }
    
    .info-box {
      background: #0f0f0f;
      border: 1px solid #2a2a2a;
      border-radius: 4px;
      padding: 20px;
      margin-bottom: 20px;
    }
    
    .info-item {
      display: flex;
      justify-content: space-between;
      padding: 10px 0;
      border-bottom: 1px solid #2a2a2a;
      font-size: 13px;
    }
    
    .info-item:last-child {
      border-bottom: none;
    }
    
    .info-label {
      color: #888;
    }
    
    .info-value {
      color: #e0e0e0;
      font-weight: 600;
      font-family: 'Courier New', monospace;
    }
    
    .error {
      color: #ff6b6b;
      font-size: 12px;
      margin-top: 10px;
      text-align: center;
    }
    
    .success {
      color: #4CAF50;
      font-size: 12px;
      margin-top: 10px;
      text-align: center;
    }
    
    .back-link {
      text-align: center;
      margin-top: 20px;
    }
    
    .back-link a {
      color: #666;
      text-decoration: none;
      font-size: 12px;
      transition: color 0.2s;
    }
    
    .back-link a:hover {
      color: #888;
    }
  </style>
</head>
<body>
  <div class="admin-container">
    <div class="header">
      <h1>Admin Panel</h1>
      <p>Secure Access Required</p>
    </div>
    
    <div class="content">
      <div class="login-form active" id="loginForm">
        <div class="form-group">
          <label for="password">Access Password</label>
          <input type="password" id="password" placeholder="Enter password" autofocus>
        </div>
        <button onclick="login()">Authenticate</button>
        <div class="error" id="loginError"></div>
        <div class="back-link">
          <a href="/">← Back to Chat</a>
        </div>
      </div>
      
      <div class="admin-panel" id="adminPanel">
        <div class="info-box">
          <div class="info-item">
            <span class="info-label">Total Messages</span>
            <span class="info-value" id="msgCount">0</span>
          </div>
          <div class="info-item">
            <span class="info-label">Storage Used</span>
            <span class="info-value" id="storage">0 KB</span>
          </div>
          <div class="info-item">
            <span class="info-label">Uptime</span>
            <span class="info-value" id="uptime">0h 0m</span>
          </div>
        </div>
        
        <button onclick="refreshStats()">Refresh Stats</button>
        <button class="danger-btn" onclick="clearAllMessages()">Clear All Messages</button>
        <div class="success" id="successMsg"></div>
        
        <div class="back-link">
          <a href="/">← Back to Chat</a>
        </div>
      </div>
    </div>
  </div>

  <script>
    function login() {
      const password = document.getElementById('password').value;
      const errorEl = document.getElementById('loginError');
      
      fetch('/admin/auth', {
        method: 'POST',
        headers: {'Content-Type': 'text/plain'},
        body: password
      })
      .then(r => {
        if (r.ok) {
          document.getElementById('loginForm').classList.remove('active');
          document.getElementById('adminPanel').classList.add('active');
          refreshStats();
        } else {
          errorEl.textContent = 'Invalid password';
          document.getElementById('password').value = '';
        }
      });
    }
    
    function refreshStats() {
      fetch('/admin/stats')
        .then(r => r.json())
        .then(data => {
          document.getElementById('msgCount').textContent = data.messages;
          document.getElementById('storage').textContent = data.storage;
          document.getElementById('uptime').textContent = data.uptime;
        });
    }
    
    function clearAllMessages() {
      if (!confirm('Are you sure you want to delete all messages? This action cannot be undone.')) {
        return;
      }
      
      fetch('/admin/clear', {method: 'POST'})
        .then(r => {
          if (r.ok) {
            document.getElementById('successMsg').textContent = 'All messages cleared successfully';
            refreshStats();
            setTimeout(() => {
              document.getElementById('successMsg').textContent = '';
            }, 3000);
          }
        });
    }
    
    document.getElementById('password').addEventListener('keypress', (e) => {
      if (e.key === 'Enter') login();
    });
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", chat_html);
}

void handleChat() {
  String html = "";
  for (const auto& line : chatLog) {
    html += line + "\n";
  }
  server.send(200, "text/html", html);
}

void handleSend() {
  if (server.method() != HTTP_POST) {
    server.send(405, "text/plain", "Method not allowed");
    return;
  }
  
  String json = server.arg("plain");
  
  int usernameStart = json.indexOf("\"username\":\"") + 12;
  int usernameEnd = json.indexOf("\"", usernameStart);
  int messageStart = json.indexOf("\"message\":\"") + 11;
  int messageEnd = json.lastIndexOf("\"");
  
  if (usernameStart < 12 || messageStart < 11) {
    server.send(400, "text/plain", "Invalid JSON");
    return;
  }
  
  String username = json.substring(usernameStart, usernameEnd);
  String message = json.substring(messageStart, messageEnd);
  
  username.trim();
  message.trim();
  
  if (message.length() == 0) {
    server.send(400, "text/plain", "Empty message");
    return;
  }
  
  username = sanitizeHTML(username);
  message = sanitizeHTML(message);
  
  if (username.length() > 20) username = username.substring(0, 20);
  if (message.length() > 500) message = message.substring(0, 500);
  
  String timestamp = getCurrentTime();
  
  String line = "<div class='message'><div class='message-header'><span class='username'>" + 
                username + "</span><span class='timestamp'>" + timestamp + 
                "</span></div><div class='message-text'>" + message + "</div></div>";
  
  chatLog.push_back(line);
  
  if (chatLog.size() > 1000) {
    chatLog.erase(chatLog.begin());
  }
  
  saveChat();
  
  Serial.println("[" + timestamp + "] " + username + ": " + message);
  
  blinkLED();
  
  server.send(200, "text/plain", "ok");
}

void handleAdmin() {
  server.send_P(200, "text/html", admin_html);
}

void handleAdminAuth() {
  if (server.method() != HTTP_POST) {
    server.send(405);
    return;
  }
  
  String pass = server.arg("plain");
  pass.trim();
  
  if (pass == adminPassword) {
    Serial.println("Admin authenticated");
    server.send(200, "text/plain", "ok");
  } else {
    Serial.println("Admin auth failed");
    server.send(401, "text/plain", "unauthorized");
  }
}

void handleAdminStats() {
  File f = LittleFS.open(chatFile, "r");
  size_t fileSize = f.size();
  f.close();
  
  unsigned long upSeconds = millis() / 1000;
  unsigned long upMinutes = upSeconds / 60;
  unsigned long upHours = upMinutes / 60;
  
  String json = "{";
  json += "\"messages\":" + String(chatLog.size()) + ",";
  json += "\"storage\":\"" + String(fileSize / 1024.0, 1) + " KB\",";
  json += "\"uptime\":\"" + String(upHours) + "h " + String(upMinutes % 60) + "m\"";
  json += "}";
  
  server.send(200, "application/json", json);
}

void handleAdminClear() {
  if (server.method() != HTTP_POST) {
    server.send(405);
    return;
  }
  
  clearChat();
  Serial.println("Admin cleared all messages");
  server.send(200, "text/plain", "cleared");
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== ESP32 Anonymous Chat ===");
  
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.println("✓ LED initialized on D2");
  
  if (!LittleFS.begin()) {
    Serial.println("LittleFS mount failed, formatting...");
    LittleFS.format();
    if (!LittleFS.begin()) {
      Serial.println("LittleFS format failed!");
      return;
    }
  }
  
  Serial.println("LittleFS mounted successfully");
  loadChat();
  
  WiFi.mode(WIFI_AP);
  WiFi.softAP("ESP32-Chat");
  
  server.on("/", handleRoot);
  server.on("/chat", handleChat);
  server.on("/send", HTTP_POST, handleSend);
  
  server.on("/admin", handleAdmin);
  server.on("/admin/auth", HTTP_POST, handleAdminAuth);
  server.on("/admin/stats", handleAdminStats);
  server.on("/admin/clear", HTTP_POST, handleAdminClear);
  
  server.begin();
  
  Serial.println("\n✓ Chat server ready");
  Serial.print("✓ Connect to WiFi: ESP32-Chat\n");
  Serial.print("✓ Chat URL: http://");
  Serial.println(WiFi.softAPIP());
  Serial.print("✓ Admin URL: http://");
  Serial.print(WiFi.softAPIP());
  Serial.println("/admin");
  Serial.println("✓ Admin password: itsme\n");
}

void loop() {
  server.handleClient();
  delay(2);
}