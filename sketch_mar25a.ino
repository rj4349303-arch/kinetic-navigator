#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "Bus_Tracking";
const char* password = "12345678";

WebServer server(80);

String busID = "BUS_101";

// Route
float lat[] = {13.0827, 13.0830, 13.0835, 13.0840, 13.0845};
float lon[] = {80.2707, 80.2710, 80.2715, 80.2720, 80.2725};

int totalPoints = 5;
int indexPos = 0;

// Passenger
int passengerCount = 0;

// Touch
const int touchPin = T0;
bool touched = false;
int threshold = 30;

// Timing
unsigned long lastMoveTime = 0;
const int moveInterval = 3000;

// Store message from dashboard
String userMessage = "";
bool messageRead = true; // Track if message has been read

//////////////////////////////////////////////////////////////
// DETAILS PAGE (BUS TRACKING UI) WITH RANDOM BUS ID
//////////////////////////////////////////////////////////////

const char detailsPage[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Smart Bus Tracking</title>
<style>
* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
}
body {
  font-family: Arial, sans-serif;
  background: linear-gradient(135deg, #0f172a, #1e293b);
  color: white;
  text-align: center;
  padding: 20px;
  min-height: 100vh;
}
h1 {
  color: #818cf8;
  margin-bottom: 20px;
  font-size: 24px;
}
.card {
  background: rgba(255,255,255,0.05);
  margin: 10px auto;
  padding: 20px;
  border-radius: 15px;
  max-width: 300px;
  backdrop-filter: blur(10px);
}
.value {
  font-size: 24px;
  font-weight: bold;
  margin-top: 8px;
}
.green { color: #4ade80; }
.yellow { color: #facc15; }
.red { color: #f87171; }
.back-btn {
  background: #1a3fa8;
  color: white;
  border: none;
  padding: 12px 24px;
  border-radius: 10px;
  font-size: 16px;
  cursor: pointer;
  margin-top: 20px;
  transition: background 0.3s;
}
.back-btn:hover { background: #2d5be3; }
</style>
</head>
<body>
<h1>🚌 Smart Bus Tracking</h1>
<div class="card"><p>Bus ID</p><div class="value" id="bus">BUS_101</div></div>
<div class="card"><p>Passengers</p><div class="value" id="passengers">0</div></div>
<div class="card"><p>Latitude</p><div class="value" id="lat">0</div></div>
<div class="card"><p>Longitude</p><div class="value" id="lon">0</div></div>
<div class="card"><p>Status</p><div class="value" id="status">NORMAL</div></div>
<div class="card"><p>Speed</p><div class="value" id="speed">--</div></div>
<div class="card"><p>Current Time</p><div class="value" id="time"></div></div>
<div class="card"><p>ETA</p><div class="value" id="eta"></div></div>
<button class="back-btn" onclick="window.location.href='/'">← Back to Navigator</button>
<script>
function getRandomBusId() {
  const busNumbers = ['101', '102', '103', '104', '105', '106', '107', '108', '109', '110'];
  const randomIndex = Math.floor(Math.random() * busNumbers.length);
  return 'BUS_' + busNumbers[randomIndex];
}

async function updateData(){
  try {
    let res = await fetch('/data');
    let data = await res.json();
    const randomBusId = getRandomBusId();
    document.getElementById('bus').innerText = randomBusId;
    document.getElementById('passengers').innerText = data.passengers;
    document.getElementById('lat').innerText = data.lat.toFixed(6);
    document.getElementById('lon').innerText = data.lon.toFixed(6);
    document.getElementById('status').innerText = data.status;
    let speedEl = document.getElementById('speed');
    speedEl.innerText = data.speed;
    if(data.speed == "FAST") speedEl.className = "value green";
    else if(data.speed == "MEDIUM") speedEl.className = "value yellow";
    else speedEl.className = "value red";
    let now = new Date();
    document.getElementById('time').innerText = now.toLocaleTimeString('en-US');
    let eta = new Date(now.getTime() + 15*60000);
    document.getElementById('eta').innerText = eta.toLocaleTimeString('en-US');
  } catch(e) {
    console.log("Error");
  }
}
setInterval(updateData, 2000);
updateData();
</script>
</body>
</html>
)=====";

//////////////////////////////////////////////////////////////
// LOGIN PAGE
//////////////////////////////////////////////////////////////

const char loginPage[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0">
<title>Login - Kinetic Navigator</title>
<style>
* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
}
body {
  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  min-height: 100vh;
  display: flex;
  justify-content: center;
  align-items: center;
  padding: 20px;
}
.login-container {
  background: white;
  border-radius: 30px;
  padding: 40px 30px;
  width: 100%;
  max-width: 400px;
  box-shadow: 0 20px 60px rgba(0,0,0,0.3);
  animation: slideUp 0.5s ease;
}
@keyframes slideUp {
  from { opacity: 0; transform: translateY(30px); }
  to { opacity: 1; transform: translateY(0); }
}
.logo {
  text-align: center;
  margin-bottom: 30px;
}
.logo-icon {
  font-size: 60px;
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  width: 80px;
  height: 80px;
  border-radius: 20px;
  display: inline-flex;
  align-items: center;
  justify-content: center;
  margin-bottom: 15px;
}
.logo h1 {
  font-size: 28px;
  color: #333;
  margin-bottom: 5px;
}
.logo p {
  color: #666;
  font-size: 14px;
}
.input-group {
  margin-bottom: 20px;
}
.input-group label {
  display: block;
  margin-bottom: 8px;
  color: #333;
  font-weight: 600;
  font-size: 14px;
}
.input-group input {
  width: 100%;
  padding: 12px 15px;
  border: 2px solid #e0e0e0;
  border-radius: 12px;
  font-size: 16px;
  transition: all 0.3s;
  outline: none;
}
.input-group input:focus {
  border-color: #667eea;
  box-shadow: 0 0 0 3px rgba(102,126,234,0.1);
}
.login-btn {
  width: 100%;
  padding: 14px;
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  color: white;
  border: none;
  border-radius: 12px;
  font-size: 16px;
  font-weight: 600;
  cursor: pointer;
  transition: transform 0.2s, box-shadow 0.2s;
}
.login-btn:hover {
  transform: translateY(-2px);
  box-shadow: 0 5px 20px rgba(102,126,234,0.4);
}
.error-msg {
  background: #fee;
  color: #c33;
  padding: 12px;
  border-radius: 10px;
  margin-bottom: 20px;
  display: none;
  font-size: 14px;
  text-align: center;
}
.back-link {
  text-align: center;
  margin-top: 20px;
}
.back-link a {
  color: #667eea;
  text-decoration: none;
  font-size: 14px;
}
.info-text {
  text-align: center;
  margin-top: 20px;
  padding-top: 20px;
  border-top: 1px solid #e0e0e0;
  color: #666;
  font-size: 12px;
}
</style>
</head>
<body>
<div class="login-container">
  <div class="logo">
    <div class="logo-icon">🚌</div>
    <h1>Kinetic Navigator</h1>
    <p>Admin Dashboard Login</p>
  </div>
  <div id="errorMsg" class="error-msg"></div>
  <div class="input-group">
    <label>👤 Username</label>
    <input type="text" id="username" placeholder="Enter your username" autocomplete="off">
  </div>
  <div class="input-group">
    <label>🔑 Password</label>
    <input type="password" id="password" placeholder="Enter admin password" autocomplete="off">
  </div>
  <button class="login-btn" onclick="handleLogin()">Login to Dashboard</button>
  <div class="back-link">
    <a href="/">← Back to Navigator</a>
  </div>
  <div class="info-text">
    🔐 Demo Credentials: Any Username + Password: 2121
  </div>
</div>
<script>
function handleLogin() {
  const username = document.getElementById('username').value.trim();
  const password = document.getElementById('password').value.trim();
  const errorMsg = document.getElementById('errorMsg');
  
  if (username === "") {
    errorMsg.style.display = 'block';
    errorMsg.innerHTML = '❌ Please enter your username';
    return;
  }
  if (password === "") {
    errorMsg.style.display = 'block';
    errorMsg.innerHTML = '❌ Please enter password';
    return;
  }
  if (password === "2121") {
    localStorage.setItem('adminUser', username);
    window.location.href = '/dashboard';
  } else {
    errorMsg.style.display = 'block';
    errorMsg.innerHTML = '❌ Invalid Password! Please enter 2121';
  }
}
document.getElementById('password').addEventListener('keypress', function(e) {
  if (e.key === 'Enter') {
    handleLogin();
  }
});
</script>
</body>
</html>
)=====";

//////////////////////////////////////////////////////////////
// DASHBOARD PAGE WITH MESSAGE BOX
//////////////////////////////////////////////////////////////

const char dashboardPage[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0">
<title>Dashboard - Kinetic Navigator</title>
<script src="https://cdn.jsdelivr.net/npm/chart.js@4.4.0/dist/chart.umd.min.js"></script>
<style>
* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
}
body {
  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
  background: #f5f7fa;
  padding: 20px;
}
.dashboard-container {
  max-width: 1400px;
  margin: 0 auto;
}
.header {
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  color: white;
  padding: 30px;
  border-radius: 20px;
  margin-bottom: 30px;
  box-shadow: 0 5px 20px rgba(0,0,0,0.1);
}
.header h1 {
  font-size: 28px;
  margin-bottom: 10px;
}
.header p {
  opacity: 0.9;
  font-size: 14px;
}
.message-section {
  background: white;
  border-radius: 15px;
  padding: 20px;
  margin-bottom: 30px;
  box-shadow: 0 2px 10px rgba(0,0,0,0.05);
}
.message-section h3 {
  color: #333;
  margin-bottom: 15px;
  font-size: 18px;
}
.message-input-group {
  display: flex;
  gap: 10px;
  flex-wrap: wrap;
}
.message-input-group textarea {
  flex: 1;
  padding: 12px;
  border: 2px solid #e0e0e0;
  border-radius: 12px;
  font-size: 14px;
  font-family: inherit;
  resize: vertical;
  min-height: 80px;
  outline: none;
}
.message-input-group textarea:focus {
  border-color: #667eea;
}
.send-btn {
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  color: white;
  border: none;
  padding: 12px 24px;
  border-radius: 12px;
  cursor: pointer;
  font-weight: 600;
  transition: transform 0.2s;
}
.send-btn:hover {
  transform: translateY(-2px);
}
.message-status {
  margin-top: 10px;
  font-size: 12px;
  color: #10b981;
  display: none;
}
.stats-grid {
  display: grid;
  grid-template-columns: repeat(auto-fit, minmax(280px, 1fr));
  gap: 20px;
  margin-bottom: 30px;
}
.stat-card {
  background: white;
  padding: 25px;
  border-radius: 15px;
  box-shadow: 0 2px 10px rgba(0,0,0,0.05);
  transition: all 0.3s;
  cursor: pointer;
}
.stat-card:hover {
  transform: translateY(-5px);
  box-shadow: 0 10px 30px rgba(0,0,0,0.15);
}
.stat-card h3 {
  color: #666;
  font-size: 13px;
  text-transform: uppercase;
  letter-spacing: 1px;
  margin-bottom: 10px;
}
.stat-card .value {
  font-size: 36px;
  font-weight: bold;
  color: #333;
}
.stat-card .trend {
  font-size: 12px;
  display: inline-block;
  padding: 4px 8px;
  border-radius: 20px;
  margin-top: 8px;
}
.trend-up { background: #d4edda; color: #155724; }
.trend-down { background: #f8d7da; color: #721c24; }
.trend-steady { background: #fff3cd; color: #856404; }
.charts-grid {
  display: grid;
  grid-template-columns: repeat(auto-fit, minmax(500px, 1fr));
  gap: 20px;
  margin-bottom: 30px;
}
.chart-card {
  background: white;
  padding: 20px;
  border-radius: 15px;
  box-shadow: 0 2px 10px rgba(0,0,0,0.05);
}
.chart-card h3 {
  color: #333;
  margin-bottom: 20px;
  font-size: 18px;
}
.chart-container {
  position: relative;
  height: 320px;
}
.data-table {
  background: white;
  border-radius: 15px;
  padding: 20px;
  box-shadow: 0 2px 10px rgba(0,0,0,0.05);
  overflow-x: auto;
}
.data-table h3 {
  margin-bottom: 20px;
  color: #333;
}
table {
  width: 100%;
  border-collapse: collapse;
}
th, td {
  padding: 12px;
  text-align: left;
  border-bottom: 1px solid #e0e0e0;
}
th {
  background: #f8f9fa;
  font-weight: 600;
  color: #555;
}
.badge {
  display: inline-block;
  padding: 4px 8px;
  border-radius: 12px;
  font-size: 11px;
  font-weight: 600;
}
.badge-low { background: #d4edda; color: #155724; }
.badge-medium { background: #fff3cd; color: #856404; }
.logout-btn, .refresh-btn {
  background: rgba(255,255,255,0.2);
  color: white;
  border: none;
  padding: 10px 20px;
  border-radius: 10px;
  cursor: pointer;
  margin-top: 15px;
  margin-right: 10px;
  font-size: 14px;
  transition: all 0.2s;
}
.logout-btn:hover, .refresh-btn:hover {
  background: rgba(255,255,255,0.3);
  transform: translateY(-2px);
}
.back-btn {
  background: #667eea;
  color: white;
  border: none;
  padding: 10px 20px;
  border-radius: 10px;
  cursor: pointer;
  margin-right: 10px;
  font-size: 14px;
}
.button-group {
  margin-top: 15px;
  display: flex;
  gap: 10px;
  flex-wrap: wrap;
}
.last-update {
  font-size: 11px;
  opacity: 0.7;
  margin-top: 10px;
}
</style>
</head>
<body>
<div class="dashboard-container">
  <div class="header">
    <h1>📊 Kinetic Navigator Dashboard</h1>
    <p id="welcomeMsg"></p>
    <div class="button-group">
      <button class="back-btn" onclick="window.location.href='/'">← Back to Navigator</button>
      <button class="refresh-btn" onclick="location.reload()">🔄 Refresh</button>
      <button class="logout-btn" onclick="logout()">🚪 Logout</button>
    </div>
    <div class="last-update" id="lastUpdate"></div>
  </div>
  
  <div class="message-section">
    <h3>📢 Send Message to Main Page</h3>
    <div class="message-input-group">
      <textarea id="messageInput" placeholder="Type your message here... This message will appear on the main page"></textarea>
      <button class="send-btn" onclick="sendMessage()">Send Message →</button>
    </div>
    <div id="messageStatus" class="message-status">✓ Message sent successfully!</div>
  </div>
  
  <div class="stats-grid">
    <div class="stat-card"><h3>🚌 Total Buses</h3><div class="value" id="totalBuses">3</div><div class="trend trend-up">↑ 12% this month</div></div>
    <div class="stat-card"><h3>🛣️ Active Routes</h3><div class="value" id="activeRoutes">3</div><div class="trend trend-up">↑ 3 new routes</div></div>
    <div class="stat-card"><h3>👥 Total Passengers</h3><div class="value" id="totalPassengers">0</div><div class="trend trend-up" id="passengerTrend">Updating...</div></div>
    <div class="stat-card"><h3>⚡ Average Speed</h3><div class="value" id="avgSpeed">42</div><div class="trend trend-steady">→ Steady</div></div>
    <div class="stat-card"><h3>💰 Revenue Today</h3><div class="value" id="revenue">5200</div><div class="trend trend-up">↑ 18% vs yesterday</div></div>
    <div class="stat-card"><h3>⏱️ On-Time Rate</h3><div class="value" id="ontimeRate">92</div><div class="trend trend-up">↑ 5% improvement</div></div>
  </div>
  
  <div class="charts-grid">
    <div class="chart-card"><h3>🚌 Bus Occupancy Distribution</h3><div class="chart-container"><canvas id="occupancyChart"></canvas></div></div>
    <div class="chart-card"><h3>⏱️ ETA by Bus Route (Minutes)</h3><div class="chart-container"><canvas id="etaChart"></canvas></div></div>
    <div class="chart-card"><h3>📈 Passenger Trend (Last 24 Hours)</h3><div class="chart-container"><canvas id="passengerChart"></canvas></div></div>
    <div class="chart-card"><h3>⚡ Speed Distribution</h3><div class="chart-container"><canvas id="speedChart"></canvas></div></div>
    <div class="chart-card"><h3>💰 Daily Revenue Trend (Last 7 Days)</h3><div class="chart-container"><canvas id="revenueChart"></canvas></div></div>
    <div class="chart-card"><h3>📊 Route Performance (Radar)</h3><div class="chart-container"><canvas id="routeChart"></canvas></div></div>
  </div>
  
  <div class="data-table">
    <h3>📋 Bus Routes Details</h3>
    <table id="busTable">
      <thead><tr><th>Route ID</th><th>Destination</th><th>ETA(min)</th><th>Distance(miles)</th><th>Occupancy</th><th>Location</th><th>Speed</th> </thead>
      <tbody id="busTableBody"></tbody>
     </table>
  </div>
</div>
<script>
const busData = [
  { id: "12A", dest: "Neelamangalam", eta: 6, dist: 1.4, occ: "Low", occVal: 28, loc: "Kuthanoor", spd: 45 },
  { id: "7C", dest: "Adhanoor", eta: 12, dist: 2.1, occ: "Medium", occVal: 58, loc: "Kuthanoor", spd: 38 },
  { id: "33B", dest: "Mannivakkam", eta: 19, dist: 3.5, occ: "Low", occVal: 32, loc: "Kuthanoor", spd: 42 }
];
let passengerHistory = [145, 162, 178, 195, 212, 228, 245, 262, 278, 295, 312, 328];
let revenueHistory = [12500, 13800, 15200, 16800, 18500, 20200, 22100];
let charts = {};

function initCharts() {
  const occCtx = document.getElementById('occupancyChart').getContext('2d');
  charts.occ = new Chart(occCtx, { type: 'bar', data: { labels: busData.map(b => b.id), datasets: [{ label: 'Occupancy %', data: busData.map(b => b.occVal), backgroundColor: ['#667eea', '#f59e0b', '#10b981'], borderRadius: 8 }] }, options: { responsive: true, maintainAspectRatio: false } });
  
  const etaCtx = document.getElementById('etaChart').getContext('2d');
  charts.eta = new Chart(etaCtx, { type: 'bar', data: { labels: busData.map(b => b.id), datasets: [{ label: 'ETA minutes', data: busData.map(b => b.eta), backgroundColor: '#667eea', borderRadius: 8 }] }, options: { responsive: true, maintainAspectRatio: false } });
  
  const passCtx = document.getElementById('passengerChart').getContext('2d');
  charts.pass = new Chart(passCtx, { type: 'line', data: { labels: ['00:00', '02:00', '04:00', '06:00', '08:00', '10:00', '12:00', '14:00', '16:00', '18:00', '20:00', '22:00'], datasets: [{ label: 'Passengers', data: passengerHistory, borderColor: '#10b981', backgroundColor: 'rgba(16,185,129,0.1)', tension: 0.4, fill: true, pointRadius: 4 }] }, options: { responsive: true, maintainAspectRatio: false } });
  
  const spdCtx = document.getElementById('speedChart').getContext('2d');
  charts.spd = new Chart(spdCtx, { type: 'pie', data: { labels: ['Fast (>60)', 'Medium (40-60)', 'Slow (<40)'], datasets: [{ data: [0, 2, 1], backgroundColor: ['#10b981', '#f59e0b', '#ef4444'] }] }, options: { responsive: true, maintainAspectRatio: false, plugins: { legend: { position: 'bottom' } } } });
  
  const revCtx = document.getElementById('revenueChart').getContext('2d');
  charts.rev = new Chart(revCtx, { type: 'line', data: { labels: ['Day1', 'Day2', 'Day3', 'Day4', 'Day5', 'Day6', 'Today'], datasets: [{ label: 'Revenue (₹)', data: revenueHistory, borderColor: '#f59e0b', backgroundColor: 'rgba(245,158,11,0.1)', tension: 0.4, fill: true, pointRadius: 5 }] }, options: { responsive: true, maintainAspectRatio: false } });
  
  const radCtx = document.getElementById('routeChart').getContext('2d');
  charts.rad = new Chart(radCtx, { type: 'radar', data: { labels: ['Punctuality', 'Passenger Sat', 'Cleanliness', 'Safety', 'Comfort', 'Speed'], datasets: [{ label: 'Route12A', data: [88, 85, 92, 90, 86, 84], backgroundColor: 'rgba(102,126,234,0.2)', borderColor: '#667eea' }, { label: 'Route7C', data: [82, 88, 85, 87, 84, 82], backgroundColor: 'rgba(245,158,11,0.2)', borderColor: '#f59e0b' }, { label: 'Route33B', data: [90, 86, 89, 92, 88, 90], backgroundColor: 'rgba(16,185,129,0.2)', borderColor: '#10b981' }] }, options: { responsive: true, maintainAspectRatio: false, scales: { r: { min: 60, max: 100 } } } });
}

async function updateDashboard() {
  try {
    const response = await fetch('/data');
    const data = await response.json();
    document.getElementById('totalPassengers').innerHTML = data.passengers;
    const avgSpeed = Math.round(busData.reduce((s, b) => s + b.spd, 0) / busData.length);
    document.getElementById('avgSpeed').innerHTML = avgSpeed;
    document.getElementById('revenue').innerHTML = busData.reduce((s, b) => s + (b.id === "12A" ? 1250 : b.id === "7C" ? 2100 : 1850), 0);
    document.getElementById('ontimeRate').innerHTML = Math.floor(85 + Math.random() * 10);
    
    const tb = document.getElementById('busTableBody');
    tb.innerHTML = '';
    busData.forEach(b => {
      const row = tb.insertRow();
      const badgeClass = b.occ === 'Low' ? 'badge-low' : 'badge-medium';
      row.insertCell(0).innerHTML = `<strong>${b.id}</strong>`;
      row.insertCell(1).innerHTML = b.dest;
      row.insertCell(2).innerHTML = b.eta;
      row.insertCell(3).innerHTML = b.dist;
      row.insertCell(4).innerHTML = `<span class="badge ${badgeClass}">${b.occ}</span>`;
      row.insertCell(5).innerHTML = b.loc;
      row.insertCell(6).innerHTML = `${b.spd} km/h`;
    });
    
    if (charts.occ) {
      charts.occ.data.datasets[0].data = busData.map(b => b.occVal);
      charts.occ.update();
      charts.eta.data.datasets[0].data = busData.map(b => b.eta);
      charts.eta.update();
      charts.spd.data.datasets[0].data = [busData.filter(b => b.spd > 60).length, busData.filter(b => b.spd >= 40 && b.spd <= 60).length, busData.filter(b => b.spd < 40).length];
      charts.spd.update();
    }
    document.getElementById('lastUpdate').innerHTML = `Last updated: ${new Date().toLocaleTimeString()}`;
  } catch(e) { console.log("Error:", e); }
}

async function sendMessage() {
  const message = document.getElementById('messageInput').value.trim();
  if (message === "") {
    alert("Please enter a message!");
    return;
  }
  
  try {
    const response = await fetch('/sendmessage', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: 'message=' + encodeURIComponent(message)
    });
    const result = await response.text();
    if (result === "OK") {
      const statusDiv = document.getElementById('messageStatus');
      statusDiv.style.display = 'block';
      document.getElementById('messageInput').value = '';
      setTimeout(() => { statusDiv.style.display = 'none'; }, 3000);
    }
  } catch(e) {
    alert("Error sending message!");
  }
}

function logout() { localStorage.removeItem('adminUser'); window.location.href = '/login'; }
function checkAuth() { const user = localStorage.getItem('adminUser'); if (!user) { window.location.href = '/login'; return false; } document.getElementById('welcomeMsg').innerHTML = `Welcome back, ${user}! 👋`; return true; }
if (checkAuth()) { initCharts(); updateDashboard(); setInterval(updateDashboard, 5000); }
</script>
</body>
</html>
)=====";

//////////////////////////////////////////////////////////////
// MAIN PAGE (KINETIC NAVIGATOR UI) WITH MESSAGE DISPLAY
//////////////////////////////////////////////////////////////

const char mainPage[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>Kinetic Navigator</title>
<style>
* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
}

body {
  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
  background: #e8edf4;
  display: flex;
  justify-content: center;
  align-items: center;
  min-height: 100vh;
}

.phone-wrap {
  width: 390px;
  height: 844px;
  background: #0a0f1e;
  border-radius: 44px;
  box-shadow: 0 30px 80px rgba(0,0,0,0.4);
  overflow: hidden;
  position: relative;
  display: flex;
  flex-direction: column;
}

.status-bar {
  background: #fff;
  padding: 12px 24px 8px;
  display: flex;
  justify-content: space-between;
  font-size: 14px;
  font-weight: 600;
  color: #111827;
}

.header {
  background: #fff;
  padding: 8px 20px 14px;
}

.header-top {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 12px;
}

.header-brand {
  display: flex;
  align-items: center;
  gap: 10px;
  font-size: 20px;
  font-weight: 700;
  color: #1a3fa8;
}

.brand-icon {
  width: 34px;
  height: 34px;
  background: #1a3fa8;
  border-radius: 9px;
  display: flex;
  align-items: center;
  justify-content: center;
  font-size: 18px;
  color: white;
}

.exit-btn {
  width: 38px;
  height: 38px;
  background: #fee2e2;
  border: none;
  border-radius: 10px;
  font-size: 18px;
  font-weight: 800;
  color: #dc2626;
  cursor: pointer;
}

.search-row {
  display: flex;
  gap: 8px;
}

.search-box {
  flex: 1;
  background: #f3f5fa;
  border: none;
  border-radius: 14px;
  padding: 12px 16px;
  font-size: 15px;
  outline: none;
}

.search-btn {
  width: 48px;
  height: 48px;
  background: #1a3fa8;
  border: none;
  border-radius: 14px;
  cursor: pointer;
  font-size: 20px;
  color: white;
  transition: transform 0.1s;
}

.search-btn:active {
  transform: scale(0.95);
}

.message-banner {
  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
  margin: 0 15px 10px 15px;
  padding: 12px 15px;
  border-radius: 12px;
  display: none;
  animation: slideDown 0.3s ease;
  z-index: 10;
}

@keyframes slideDown {
  from {
    opacity: 0;
    transform: translateY(-20px);
  }
  to {
    opacity: 1;
    transform: translateY(0);
  }
}

.message-banner.show {
  display: flex;
  align-items: center;
  justify-content: space-between;
}

.message-text {
  color: white;
  font-size: 13px;
  font-weight: 500;
  flex: 1;
  word-break: break-word;
}

.message-close {
  background: rgba(255,255,255,0.2);
  border: none;
  color: white;
  font-size: 18px;
  cursor: pointer;
  width: 28px;
  height: 28px;
  border-radius: 50%;
  display: flex;
  align-items: center;
  justify-content: center;
  transition: background 0.2s;
}

.message-close:hover {
  background: rgba(255,255,255,0.3);
}

.map-area {
  flex: 1;
  position: relative;
  background: #0d1b2a;
  overflow: hidden;
}

.map-canvas {
  width: 100%;
  height: 100%;
  position: absolute;
}

.location-pin {
  position: absolute;
  left: 50%;
  top: 50%;
  transform: translate(-50%, -60%);
  text-align: center;
  z-index: 5;
  transition: all 0.5s ease-in-out;
}

.pin-label {
  background: #1a3fa8;
  color: white;
  font-size: 13px;
  font-weight: 700;
  padding: 6px 14px;
  border-radius: 20px;
  white-space: nowrap;
  margin-bottom: 6px;
}

.pin-dot {
  width: 14px;
  height: 14px;
  background: #1a3fa8;
  border: 3px solid white;
  border-radius: 50%;
  margin: 0 auto;
  animation: pulse 1.8s infinite;
}

@keyframes pulse {
  0%, 100% { box-shadow: 0 0 0 4px rgba(26,63,168,0.3); }
  50% { box-shadow: 0 0 0 10px rgba(26,63,168,0.1); }
}

.bottom-sheet {
  background: rgba(245,247,252,0.98);
  border-radius: 26px 26px 0 0;
  flex-shrink: 0;
  max-height: 320px;
  transition: max-height 0.3s ease;
  overflow-y: auto;
}

.bottom-sheet.expanded {
  max-height: 550px;
}

.sheet-handle {
  width: 40px;
  height: 4px;
  background: #d1d5db;
  border-radius: 2px;
  margin: 12px auto 8px;
}

.trip-card {
  padding: 12px 18px 16px;
}

.trip-label {
  font-size: 11px;
  font-weight: 700;
  color: #9ca3af;
  text-transform: uppercase;
  letter-spacing: 1px;
  margin-bottom: 8px;
}

.trip-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 14px;
}

.trip-title {
  font-size: 20px;
  font-weight: 800;
  color: #111827;
}

.status-badge {
  background: #dcfce7;
  color: #16a34a;
  font-size: 11px;
  font-weight: 800;
  padding: 5px 10px;
  border-radius: 20px;
  display: flex;
  align-items: center;
  gap: 5px;
}

.stat-row {
  display: flex;
  gap: 8px;
  margin-bottom: 14px;
}

.stat-box {
  flex: 1;
  background: white;
  border-radius: 14px;
  padding: 10px 8px;
  text-align: center;
  box-shadow: 0 1px 3px rgba(0,0,0,0.05);
}

.stat-val {
  font-size: 20px;
  font-weight: 800;
  line-height: 1;
}

.stat-val.blue {
  color: #1a3fa8;
}

.stat-lbl {
  font-size: 10px;
  font-weight: 700;
  color: #9ca3af;
  margin-top: 4px;
}

.next-stop-row {
  display: flex;
  justify-content: space-between;
  align-items: center;
}

.next-stop-info {
  display: flex;
  align-items: center;
  gap: 10px;
}

.ns-icon {
  width: 34px;
  height: 34px;
  background: #eff3ff;
  border-radius: 50%;
  display: flex;
  align-items: center;
  justify-content: center;
  font-size: 14px;
}

.ns-label {
  font-size: 11px;
  color: #9ca3af;
}

.ns-name {
  font-size: 14px;
  font-weight: 800;
  color: #111827;
}

.view-btn {
  background: #1a3fa8;
  color: white;
  border: none;
  border-radius: 14px;
  padding: 10px 18px;
  font-weight: 800;
  font-size: 13px;
  cursor: pointer;
}

.bus-results {
  display: none;
  padding: 8px 14px 20px;
  flex-direction: column;
  gap: 10px;
}

.bus-results.show {
  display: flex;
}

.results-title {
  font-size: 13px;
  font-weight: 800;
  color: #6b7280;
  text-transform: uppercase;
  padding: 4px 4px 8px;
  display: flex;
  align-items: center;
  gap: 8px;
  flex-wrap: wrap;
}

.results-count {
  background: #1a3fa8;
  color: white;
  font-size: 11px;
  font-weight: 800;
  padding: 3px 10px;
  border-radius: 20px;
}

.results-exit-btn {
  width: 28px;
  height: 28px;
  background: #fee2e2;
  border: none;
  border-radius: 8px;
  font-size: 14px;
  font-weight: 800;
  color: #dc2626;
  cursor: pointer;
  margin-left: auto;
}

.bus-card {
  background: white;
  border-radius: 16px;
  padding: 12px 14px;
  display: flex;
  align-items: center;
  gap: 12px;
  box-shadow: 0 2px 8px rgba(0,0,0,0.06);
  border-left: 4px solid;
  cursor: pointer;
  transition: all 0.2s;
}

.bus-card:active {
  transform: scale(0.98);
}

.bus-card:first-child { border-left-color: #2d5be3; }
.bus-card:nth-child(2) { border-left-color: #f59e0b; }
.bus-card:nth-child(3) { border-left-color: #10b981; }

.bus-icon-wrap {
  width: 44px;
  height: 44px;
  border-radius: 12px;
  background: #eff3ff;
  display: flex;
  align-items: center;
  justify-content: center;
  font-size: 22px;
}

.bus-info {
  flex: 1;
}

.bus-route {
  font-size: 15px;
  font-weight: 800;
  color: #111827;
}

.bus-dest {
  font-size: 12px;
  color: #6b7280;
  margin-top: 2px;
}

.bus-locations {
  font-size: 10px;
  color: #9ca3af;
  margin-top: 3px;
}

.bus-timing {
  text-align: right;
}

.bus-eta {
  font-size: 20px;
  font-weight: 800;
  color: #1a3fa8;
  line-height: 1;
}

.bus-eta-lbl {
  font-size: 9px;
  font-weight: 700;
  color: #9ca3af;
}

.bus-occ {
  font-size: 9px;
  font-weight: 700;
  padding: 2px 8px;
  border-radius: 10px;
  margin-top: 4px;
  display: inline-block;
}

.occ-low { background: #dcfce7; color: #15803d; }
.occ-med { background: #fef3c7; color: #b45309; }

.nav-bar {
  background: white;
  display: flex;
  padding: 8px 0 18px;
  border-top: 1px solid #f0f1f5;
}

.nav-item {
  flex: 1;
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 4px;
  cursor: pointer;
  padding: 6px 0;
  border: none;
  background: none;
}

.nav-icon {
  font-size: 22px;
}

.nav-lbl {
  font-size: 10px;
  font-weight: 800;
}

.nav-item.active .nav-lbl {
  color: #1a3fa8;
}

.nav-item:not(.active) .nav-lbl {
  color: #9ca3af;
}

.loading-overlay {
  position: absolute;
  inset: 0;
  background: rgba(10,15,30,0.8);
  display: flex;
  align-items: center;
  justify-content: center;
  z-index: 20;
  opacity: 0;
  pointer-events: none;
  transition: opacity 0.3s;
}

.loading-overlay.show {
  opacity: 1;
  pointer-events: all;
}

.spinner {
  width: 44px;
  height: 44px;
  border: 3px solid rgba(255,255,255,0.2);
  border-top-color: #00e5c8;
  border-radius: 50%;
  animation: spin 0.7s linear infinite;
}

@keyframes spin {
  to { transform: rotate(360deg); }
}

.modal-overlay {
  position: absolute;
  inset: 0;
  background: rgba(10,15,30,0.85);
  display: flex;
  align-items: center;
  justify-content: center;
  z-index: 30;
  opacity: 0;
  pointer-events: none;
  transition: opacity 0.25s;
}

.modal-overlay.show {
  opacity: 1;
  pointer-events: all;
}

.modal-box {
  background: white;
  border-radius: 24px;
  padding: 28px 24px 20px;
  width: 280px;
  text-align: center;
}

.modal-icon {
  font-size: 44px;
  margin-bottom: 12px;
}

.modal-title {
  font-size: 18px;
  font-weight: 800;
  margin-bottom: 8px;
}

.modal-msg {
  font-size: 13px;
  color: #6b7280;
  margin-bottom: 24px;
}

.modal-actions {
  display: flex;
  gap: 12px;
}

.modal-cancel, .modal-confirm {
  flex: 1;
  padding: 12px;
  border-radius: 14px;
  font-weight: 800;
  font-size: 14px;
  cursor: pointer;
}

.modal-cancel {
  background: #f3f4f6;
  border: none;
  color: #374151;
}

.modal-confirm {
  background: #dc2626;
  border: none;
  color: white;
}
</style>
</head>
<body>
<div class="phone-wrap">
  <div class="loading-overlay" id="loadingOverlay"><div class="spinner"></div></div>
  <div class="modal-overlay" id="exitModal"><div class="modal-box"><div class="modal-icon">🚌</div><div class="modal-title">Exit Navigator?</div><div class="modal-msg">Your trip data will not be saved.</div><div class="modal-actions"><button class="modal-cancel" onclick="closeModal()">Stay</button><button class="modal-confirm" onclick="exitApp()">Exit</button></div></div></div>
  <div class="status-bar"><span>9:41</span><span>📶 🔋</span></div>
  <div class="header"><div class="header-top"><div class="header-brand"><div class="brand-icon">🚌</div>Kinetic Navigator</div><button class="exit-btn" onclick="confirmExit()">✕</button></div><div class="search-row"><input class="search-box" type="text" id="searchInput" placeholder="airport, station, mall, hospital..."><button class="search-btn" id="searchBtn">🔍</button></div></div>
  <div id="messageBanner" class="message-banner"><div id="messageText" class="message-text"></div><button class="message-close" onclick="closeMessage()">✕</button></div>
  <div class="map-area"><canvas class="map-canvas" id="mapCanvas"></canvas><div class="location-pin" id="locationPin"><div class="pin-label">📍 Kuthanoor</div><div class="pin-dot"></div></div></div>
  <div class="bottom-sheet" id="bottomSheet"><div class="sheet-handle"></div><div class="trip-card" id="tripCard"><div class="trip-label">CURRENT TRIP</div><div class="trip-header"><div class="trip-title" id="tripTitle">—</div><div class="status-badge" id="statusBadge" style="display:none"><span style="width:7px;height:7px;background:#22c55e;border-radius:50%;display:inline-block;"></span> ON-TIME</div></div><div class="stat-row"><div class="stat-box"><div class="stat-val blue" id="statMin">0</div><div class="stat-lbl">MIN AWAY</div></div><div class="stat-box"><div class="stat-val" id="statMiles">0</div><div class="stat-lbl">MILES</div></div><div class="stat-box"><div class="stat-val" id="statOcc">Low</div><div class="stat-lbl">OCCUPANCY</div></div></div><div class="next-stop-row"><div class="next-stop-info"><div class="ns-icon">➤</div><div><div class="ns-label">CURRENT STOP</div><div class="ns-name" id="stopName">Kuthanoor</div></div></div><button class="view-btn" onclick="window.location.href='/details'">View Details</button></div></div><div class="bus-results" id="busResults"><div class="results-title">🚍 RESULTS FOR "<span id="searchedLocation" style="color:#1a3fa8;"></span>"<span class="results-count" id="resultsCount">0</span><button class="results-exit-btn" onclick="closeResults()">✕</button></div><div id="busResultsList"></div></div></div>
  <div class="nav-bar"><button class="nav-item active" onclick="switchNav(this)"><div class="nav-icon">🗺️</div><div class="nav-lbl">Map</div></button><button class="nav-item" onclick="switchNav(this)"><div class="nav-icon">↕️</div><div class="nav-lbl">Routes</div></button><button class="nav-item" onclick="switchNav(this)"><div class="nav-icon">🔍</div><div class="nav-lbl">Search</div></button><button class="nav-item" onclick="window.location.href='/login'"><div class="nav-icon">👤</div><div class="nav-lbl">Profile</div></button></div>
</div>

<script>
// Function to check for messages
let lastMessage = "";

async function checkMessage() {
  try {
    const response = await fetch('/getmessage');
    const data = await response.json();
    if (data.message && data.message !== "" && data.message !== lastMessage) {
      lastMessage = data.message;
      showMessage(data.message);
    }
  } catch(e) {
    console.log("Error checking message:", e);
  }
}

function showMessage(message) {
  const banner = document.getElementById('messageBanner');
  const text = document.getElementById('messageText');
  text.innerHTML = "📢 " + message;
  banner.classList.add('show');
  
  // Auto-hide after 10 seconds
  setTimeout(() => {
    banner.classList.remove('show');
  }, 10000);
}

function closeMessage() {
  const banner = document.getElementById('messageBanner');
  banner.classList.remove('show');
}

const routePaths = {
  "Bus 12A – Neelamangalam": { points: [{ x: 0.35, y: 0.65 }, { x: 0.45, y: 0.55 }, { x: 0.55, y: 0.48 }, { x: 0.65, y: 0.42 }, { x: 0.75, y: 0.38 }], color: "#2d5be3" },
  "Bus 7C – Adhanoor": { points: [{ x: 0.25, y: 0.55 }, { x: 0.35, y: 0.52 }, { x: 0.48, y: 0.50 }, { x: 0.62, y: 0.48 }, { x: 0.75, y: 0.45 }], color: "#f59e0b" },
  "Bus 33B – Mannivakkam": { points: [{ x: 0.30, y: 0.70 }, { x: 0.42, y: 0.65 }, { x: 0.54, y: 0.60 }, { x: 0.68, y: 0.55 }, { x: 0.80, y: 0.50 }], color: "#10b981" }
};

let currentRoute = null, animationInterval = null, isMoving = false;
const buses = [
  { id: "12A", name: "Bus 12A – Neelamangalam", destination: "Neelamangalam via GST Road", eta: "6", miles: "1.4", occupancy: "Low", stop: "Neelamangalam Bus Stop", locations: ["airport", "station", "railway", "mall", "shopping", "market", "downtown"] },
  { id: "7C", name: "Bus 7C – Adhanoor", destination: "Adhanoor via Tambaram Rd", eta: "12", miles: "2.1", occupancy: "Medium", stop: "Adhanoor Bus Stop", locations: ["station", "hospital", "medical", "university", "college", "school", "park"] },
  { id: "33B", name: "Bus 33B – Mannivakkam", destination: "Mannivakkam via Vandalur", eta: "19", miles: "3.5", occupancy: "Low", stop: "Mannivakkam Bus Stop", locations: ["airport", "tech", "business", "corporate", "office", "it park"] }
];

function drawRouteLines() {
  const w = canvas.width, h = canvas.height;
  for (let routeName in routePaths) {
    const route = routePaths[routeName];
    ctx.beginPath();
    const pts = route.points;
    ctx.moveTo(pts[0].x * w, pts[0].y * h);
    for (let i = 1; i < pts.length; i++) ctx.lineTo(pts[i].x * w, pts[i].y * h);
    ctx.strokeStyle = route.color + "80";
    ctx.lineWidth = 3;
    ctx.stroke();
    ctx.fillStyle = route.color;
    for (let i = 0; i < pts.length; i++) {
      ctx.beginPath();
      ctx.arc(pts[i].x * w, pts[i].y * h, 4, 0, Math.PI * 2);
      ctx.fill();
      ctx.fillStyle = "white";
      ctx.beginPath();
      ctx.arc(pts[i].x * w, pts[i].y * h, 2, 0, Math.PI * 2);
      ctx.fill();
      ctx.fillStyle = route.color;
    }
  }
}

function animateKuthanoorOnRoute(routeName) {
  if (animationInterval) { clearInterval(animationInterval); isMoving = false; }
  const route = routePaths[routeName];
  if (!route) return;
  currentRoute = route;
  isMoving = true;
  updatePinPosition(route.points[0]);
  let step = 0, totalSteps = 50, pointIndex = 0;
  animationInterval = setInterval(() => {
    if (!currentRoute || !isMoving) return;
    const points = currentRoute.points;
    if (pointIndex >= points.length - 1) { isMoving = false; clearInterval(animationInterval); animationInterval = null; return; }
    const start = points[pointIndex], end = points[pointIndex + 1], t = step / totalSteps;
    if (t >= 1) { pointIndex++; step = 0; updatePinPosition(points[pointIndex]); }
    else { const x = start.x + (end.x - start.x) * t, y = start.y + (end.y - start.y) * t; updatePinPosition({ x, y }); step++; }
  }, 50);
}

function updatePinPosition(point) { const pin = document.getElementById('locationPin'), w = canvas.width, h = canvas.height; pin.style.left = (point.x * w) + 'px'; pin.style.top = (point.y * h) + 'px'; }

function searchBuses() {
  const query = document.getElementById('searchInput').value.trim().toLowerCase();
  if (query === "") { alert("Please enter a location!\nTry: airport, station, mall, hospital"); return; }
  document.getElementById('loadingOverlay').classList.add('show');
  setTimeout(() => {
    document.getElementById('loadingOverlay').classList.remove('show');
    const results = buses.filter(b => b.locations.some(l => query.includes(l) || l.includes(query)));
    const display = results.length > 0 ? results : buses;
    document.getElementById('searchedLocation').innerHTML = query + (results.length === 0 ? " (showing all)" : "");
    document.getElementById('resultsCount').innerHTML = display.length;
    let html = '';
    for (let b of display) {
      html += `<div class="bus-card" onclick="selectBus('${b.name}', '${b.eta}', '${b.miles}', '${b.occupancy}', '${b.stop}')"><div class="bus-icon-wrap">🚌</div><div class="bus-info"><div class="bus-route">${b.name}</div><div class="bus-dest">${b.destination}</div><div class="bus-locations">📍 Serves: ${b.locations.slice(0,3).join(', ')}</div></div><div class="bus-timing"><div class="bus-eta">${b.eta}</div><div class="bus-eta-lbl">min away</div><div class="bus-occ ${b.occupancy === 'Low' ? 'occ-low' : 'occ-med'}">${b.occupancy}</div></div></div>`;
    }
    document.getElementById('busResultsList').innerHTML = html;
    document.getElementById('tripCard').style.display = 'none';
    document.getElementById('busResults').classList.add('show');
    document.getElementById('bottomSheet').classList.add('expanded');
  }, 500);
}

function selectBus(routeName, minAway, miles, occupancy, stopName) {
  document.getElementById('tripTitle').innerHTML = routeName;
  document.getElementById('statMin').innerHTML = minAway;
  document.getElementById('statMiles').innerHTML = miles;
  document.getElementById('statOcc').innerHTML = occupancy;
  document.getElementById('stopName').innerHTML = stopName;
  document.getElementById('statusBadge').style.display = 'flex';
  animateKuthanoorOnRoute(routeName);
  closeResults();
}

function closeResults() {
  document.getElementById('busResults').classList.remove('show');
  document.getElementById('tripCard').style.display = 'block';
  document.getElementById('bottomSheet').classList.remove('expanded');
  document.getElementById('searchInput').value = '';
}

function switchNav(el) { document.querySelectorAll('.nav-item').forEach(n => n.classList.remove('active')); el.classList.add('active'); }
function confirmExit() { document.getElementById('exitModal').classList.add('show'); }
function closeModal() { document.getElementById('exitModal').classList.remove('show'); }
function exitApp() { const wrap = document.querySelector('.phone-wrap'); wrap.style.transition = 'opacity 0.3s'; wrap.style.opacity = '0'; setTimeout(() => { wrap.innerHTML = '<div style="display:flex;flex-direction:column;align-items:center;justify-content:center;height:100%;background:#0a0f1e;color:#fff;gap:12px;"><div style="font-size:56px;">🚌</div><div style="font-size:20px;font-weight:700;color:#4a80f5;">Kinetic Navigator</div><div style="font-size:13px;">Thanks for riding!</div><button onclick="location.reload()" style="margin-top:16px;padding:12px 28px;background:#1a3fa8;color:#fff;border:none;border-radius:14px;cursor:pointer;">Relaunch</button></div>'; wrap.style.opacity = '1'; }, 300); }

const canvas = document.getElementById('mapCanvas'), ctx = canvas.getContext('2d');
function drawMap() { const w = canvas.width, h = canvas.height; ctx.fillStyle = '#0d1b2a'; ctx.fillRect(0, 0, w, h); ctx.strokeStyle = 'rgba(74,128,245,0.2)'; ctx.lineWidth = 0.5; for (let x = 0; x < w; x += 35) { ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, h); ctx.stroke(); } for (let y = 0; y < h; y += 35) { ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke(); } drawRouteLines(); ctx.strokeStyle = 'rgba(100,180,255,0.3)'; ctx.lineWidth = 2; ctx.beginPath(); ctx.moveTo(w * 0.2, h * 0.3); ctx.lineTo(w * 0.8, h * 0.7); ctx.stroke(); ctx.beginPath(); ctx.moveTo(w * 0.15, h * 0.65); ctx.lineTo(w * 0.85, h * 0.35); ctx.stroke(); }
function resizeCanvas() { const rect = canvas.parentElement.getBoundingClientRect(); canvas.width = rect.width; canvas.height = rect.height; drawMap(); if (currentRoute && currentRoute.points && isMoving) updatePinPosition(currentRoute.points[0]); }
window.addEventListener('resize', resizeCanvas); resizeCanvas();
document.getElementById('searchBtn').addEventListener('click', searchBuses);
document.getElementById('searchInput').addEventListener('keypress', e => { if (e.key === 'Enter') searchBuses(); });

// Check for messages every 2 seconds
setInterval(checkMessage, 2000);
checkMessage();
</script>
</body>
</html>
)=====";

//////////////////////////////////////////////////////////////
// ROUTES
//////////////////////////////////////////////////////////////

void handleRoot() {
  server.send(200, "text/html", mainPage);
}

void handleLogin() {
  server.send(200, "text/html", loginPage);
}

void handleDashboard() {
  server.send(200, "text/html", dashboardPage);
}

void handleDetails() {
  server.send(200, "text/html", detailsPage);
}

void handleData() {
  String status = "NORMAL";
  if (passengerCount > 20) status = "FULL";
  
  int speedValue = random(20, 80);
  String speedStatus;
  if (speedValue > 60) speedStatus = "FAST";
  else if (speedValue > 40) speedStatus = "MEDIUM";
  else speedStatus = "SLOW";
  
  String json = "{";
  json += "\"id\":\"" + busID + "\",";
  json += "\"lat\":" + String(lat[indexPos], 6) + ",";
  json += "\"lon\":" + String(lon[indexPos], 6) + ",";
  json += "\"passengers\":" + String(passengerCount) + ",";
  json += "\"status\":\"" + status + "\",";
  json += "\"speed\":\"" + speedStatus + "\"";
  json += "}";
  
  server.send(200, "application/json", json);
}

// Handle sending message from dashboard
void handleSendMessage() {
  if (server.hasArg("message")) {
    userMessage = server.arg("message");
    server.send(200, "text/plain", "OK");
    Serial.println("Message received: " + userMessage);
  } else {
    server.send(400, "text/plain", "No message");
  }
}

// Handle getting message for main page
void handleGetMessage() {
  String json = "{";
  json += "\"message\":\"" + userMessage + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

//////////////////////////////////////////////////////////////
// SETUP & LOOP
//////////////////////////////////////////////////////////////

void setup() {
  Serial.begin(115200);
  WiFi.softAP(ssid, password);
  
  Serial.println("\n==================================");
  Serial.println("🚌 Kinetic Navigator Ready!");
  Serial.println("==================================");
  Serial.print("📡 WiFi Name: ");
  Serial.println(ssid);
  Serial.print("🔑 Password: ");
  Serial.println(password);
  Serial.print("🌐 IP Address: ");
  Serial.println(WiFi.softAPIP());
  Serial.println("==================================");
  Serial.println("Open browser and go to: http://" + WiFi.softAPIP().toString());
  Serial.println("\n🔍 Try searching: airport, station, mall, hospital");
  Serial.println("📍 Select any bus to see Kuthanoor move along the route!");
  Serial.println("👤 Click Profile -> Login with Password: 2121");
  Serial.println("💬 On Dashboard, send messages that appear on the main page!");
  Serial.println("==================================\n");
  
  server.on("/", handleRoot);
  server.on("/login", handleLogin);
  server.on("/dashboard", handleDashboard);
  server.on("/details", handleDetails);
  server.on("/data", handleData);
  server.on("/sendmessage", HTTP_POST, handleSendMessage);
  server.on("/getmessage", HTTP_GET, handleGetMessage);
  
  server.begin();
}

void loop() {
  server.handleClient();
  
  if (millis() - lastMoveTime > moveInterval) {
    indexPos++;
    if (indexPos >= totalPoints) indexPos = 0;
    lastMoveTime = millis();
  }
  
  int touchValue = touchRead(touchPin);
  if (touchValue < threshold && !touched) {
    passengerCount++;
    touched = true;
  }
  if (touchValue > threshold) {
    touched = false;
  }
}