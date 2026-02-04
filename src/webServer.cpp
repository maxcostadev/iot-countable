/**
 * @file webServer.cpp
 * @brief Implementation of Web Server and Dashboard
 * @date 2026-02-04
 */

#include "webServer.h"
#include "config.h"
#include <ESPmDNS.h>

// ==================== CONSTRUCTOR / DESTRUCTOR ====================

WebServerManager::WebServerManager(DataManager& dataManager, ConnectivityManager& connectivity) 
    : dataManagerRef(dataManager),
      connectivityRef(connectivity),
      server(nullptr),
      wifiConnected(false),
      lastReconnectAttempt(0) {
}

WebServerManager::~WebServerManager() {
    if (server) {
        delete server;
    }
    WiFi.disconnect();
}

// ==================== PUBLIC METHODS ====================

bool WebServerManager::begin() {
    #if !ENABLE_WIFI
    DEBUG_PRINT("WiFi disabled in configuration");
    return false;
    #endif

    DEBUG_PRINT("Initializing WiFi...");
    
    if (!connectWiFi()) {
        DEBUG_PRINT("✗ WiFi connection failed");
        return false;
    }

    DEBUG_PRINT("✓ WiFi connected");
    DEBUG_PRINT("  IP Address: " + WiFi.localIP().toString());

    // Setup mDNS
    if (MDNS.begin(WIFI_HOSTNAME)) {
        DEBUG_PRINT("  mDNS: http://" + String(WIFI_HOSTNAME) + ".local");
        MDNS.addService("http", "tcp", WEBSERVER_PORT);
    }

    // Create web server
    server = new AsyncWebServer(WEBSERVER_PORT);
    setupRoutes();
    server->begin();

    DEBUG_PRINT("✓ Web server started on port " + String(WEBSERVER_PORT));
    wifiConnected = true;

    return true;
}

bool WebServerManager::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

String WebServerManager::getIPAddress() {
    return WiFi.localIP().toString();
}

void WebServerManager::loop() {
    // Reconnect WiFi if disconnected
    if (!isConnected() && millis() - lastReconnectAttempt > 30000) {
        lastReconnectAttempt = millis();
        DEBUG_PRINT("WiFi disconnected, attempting reconnect...");
        connectWiFi();
    }
}

// ==================== PRIVATE METHODS ====================

bool WebServerManager::connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(WIFI_HOSTNAME);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < 15000) {
        delay(500);
        DEBUG_PRINT(".");
    }

    return WiFi.status() == WL_CONNECTED;
}

void WebServerManager::setupRoutes() {
    // Serve main dashboard
    server->on("/", HTTP_GET, [this](AsyncWebServerRequest *request) {
        request->send(200, "text/html", getIndexHTML());
    });

    // Serve CSS
    server->on("/style.css", HTTP_GET, [this](AsyncWebServerRequest *request) {
        request->send(200, "text/css", getCSS());
    });

    // Serve JavaScript
    server->on("/app.js", HTTP_GET, [this](AsyncWebServerRequest *request) {
        request->send(200, "application/javascript", getJavaScript());
    });

    // API: Current statistics
    server->on("/api/stats", HTTP_GET, [this](AsyncWebServerRequest *request) {
        request->send(200, "application/json", getStatsJSON());
    });

    // API: Counts by period
    server->on("/api/counts", HTTP_GET, [this](AsyncWebServerRequest *request) {
        String period = request->hasParam("period") ? request->getParam("period")->value() : "day";
        String date = request->hasParam("date") ? request->getParam("date")->value() : "";
        
        request->send(200, "application/json", getCountsByPeriod(period, date));
    });

    // API: Reset counts (with confirmation)
    server->on("/api/reset", HTTP_POST, [this](AsyncWebServerRequest *request) {
        if (request->hasParam("confirm", true)) {
            String confirm = request->getParam("confirm", true)->value();
            if (confirm == "yes") {
                dataManagerRef.reset();
                request->send(200, "application/json", "{\"success\":true,\"message\":\"Counts reset\"}");
            } else {
                request->send(400, "application/json", "{\"success\":false,\"error\":\"Confirmation required\"}");
            }
        } else {
            request->send(400, "application/json", "{\"success\":false,\"error\":\"Missing confirmation\"}");
        }
    });

    // API: GPS location
    server->on("/api/gps", HTTP_GET, [this](AsyncWebServerRequest *request) {
        float lat = 0, lon = 0, altitude = 0, speed = 0;
        int satellites = 0;
        
        StaticJsonDocument<256> doc;
        
        if (connectivityRef.getGPSLocation(lat, lon, altitude, speed, satellites)) {
            doc["success"] = true;
            doc["latitude"] = lat;
            doc["longitude"] = lon;
            doc["altitude"] = altitude;
            doc["speed"] = speed;
            doc["satellites"] = satellites;
            doc["maps_link"] = "https://www.google.com/maps?q=" + String(lat, 6) + "," + String(lon, 6);
        } else {
            doc["success"] = false;
            doc["error"] = "GPS fix not available";
            doc["latitude"] = 0;
            doc["longitude"] = 0;
        }
        
        String output;
        serializeJson(doc, output);
        request->send(200, "application/json", output);
    });

    // API: Filtered counts by specific date
    server->on("/api/counts/filter", HTTP_GET, [this](AsyncWebServerRequest *request) {
        int year = request->hasParam("year") ? request->getParam("year")->value().toInt() : 0;
        int month = request->hasParam("month") ? request->getParam("month")->value().toInt() : 0;
        int day = request->hasParam("day") ? request->getParam("day")->value().toInt() : 0;
        
        StaticJsonDocument<512> doc;
        doc["success"] = true;
        
        if (year > 0 && month > 0 && day > 0) {
            // Specific day
            uint32_t count = dataManagerRef.getCountsForDay(year, month, day);
            doc["type"] = "day";
            doc["year"] = year;
            doc["month"] = month;
            doc["day"] = day;
            doc["count"] = count;
            doc["date"] = String(year) + "-" + (month < 10 ? "0" : "") + String(month) + "-" + (day < 10 ? "0" : "") + String(day);
            
            // Add hourly breakdown
            uint32_t hourly[24];
            dataManagerRef.getHourlyBreakdown(year, month, day, hourly);
            JsonArray hourlyArray = doc.createNestedArray("hourly");
            for (int h = 0; h < 24; h++) {
                hourlyArray.add(hourly[h]);
            }
        } else if (year > 0 && month > 0) {
            // Specific month
            uint32_t count = dataManagerRef.getCountsForMonth(year, month);
            doc["type"] = "month";
            doc["year"] = year;
            doc["month"] = month;
            doc["count"] = count;
        } else if (year > 0) {
            // Specific year
            uint32_t count = dataManagerRef.getCountsForYear(year);
            doc["type"] = "year";
            doc["year"] = year;
            doc["count"] = count;
        } else {
            doc["success"] = false;
            doc["error"] = "Invalid parameters. Use: year, month (optional), day (optional)";
        }
        
        String output;
        serializeJson(doc, output);
        request->send(200, "application/json", output);
    });

    // 404 handler
    server->onNotFound([](AsyncWebServerRequest *request) {
        request->send(404, "text/plain", "Not found");
    });
}

String WebServerManager::getIndexHTML() {
    return R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Zipline Counter Dashboard</title>
    <link rel="stylesheet" href="/style.css">
    <script src="https://cdn.jsdelivr.net/npm/chart.js@4.4.0/dist/chart.umd.min.js"></script>
</head>
<body>
    <div class="container">
        <header>
            <h1>🎢 Zipline Passenger Counter</h1>
            <p class="subtitle">Dashboard de Monitoramento</p>
        </header>

        <div class="stats-grid">
            <div class="stat-card">
                <div class="stat-icon">📊</div>
                <div class="stat-content">
                    <h3>Total de Passageiros</h3>
                    <p class="stat-value" id="totalCount">-</p>
                </div>
            </div>
            
            <div class="stat-card">
                <div class="stat-icon">📅</div>
                <div class="stat-content">
                    <h3>Hoje</h3>
                    <p class="stat-value" id="todayCount">-</p>
                </div>
            </div>
            
            <div class="stat-card">
                <div class="stat-icon">☁️</div>
                <div class="stat-content">
                    <h3>Sincronizados</h3>
                    <p class="stat-value" id="syncedCount">-</p>
                </div>
            </div>
            
            <div class="stat-card">
                <div class="stat-icon">💾</div>
                <div class="stat-content">
                    <h3>Aguardando Sync</h3>
                    <p class="stat-value" id="unsyncedCount">-</p>
                </div>
            </div>
        </div>

        <div class="network-status" id="networkStatus">
            <div class="network-indicator">
                <span class="status-dot" id="statusDot"></span>
                <span class="status-text" id="statusText">Verificando conexão...</span>
            </div>
            <div class="network-details">
                <div class="network-item">
                    <span class="network-label">📶 Operadora:</span>
                    <span class="network-value" id="networkOperator">-</span>
                </div>
                <div class="network-item">
                    <span class="network-label">📶 Sinal:</span>
                    <span class="network-value" id="signalStrength">-</span>
                </div>
                <div class="network-item">
                    <span class="network-label">🌐 IP 4G:</span>
                    <span class="network-value" id="networkIP">-</span>
                </div>
            </div>
        </div>

        <div class="filter-section">
            <h2>Filtrar por Período</h2>
            <div class="filter-controls">
                <select id="periodFilter" onchange="updateChart()">
                    <option value="day">Hoje</option>
                    <option value="week">Esta Semana</option>
                    <option value="month" selected>Este Mês</option>
                    <option value="year">Este Ano</option>
                </select>
                <input type="date" id="dateFilter" onchange="updateChart()">
                <button onclick="updateChart()" class="btn-primary">Atualizar</button>
            </div>
        </div>

        <div class="chart-container">
            <canvas id="countsChart"></canvas>
        </div>

        <div class="info-section">
            <h3>Informações do Sistema</h3>
            <div class="info-grid">
                <div class="info-item">
                    <span class="info-label">Device ID:</span>
                    <span class="info-value" id="deviceId">-</span>
                </div>
                <div class="info-item">
                    <span class="info-label">Cache:</span>
                    <span class="info-value" id="cacheUsage">-</span>
                </div>
                <div class="info-item">
                    <span class="info-label">Uptime:</span>
                    <span class="info-value" id="uptime">-</span>
                </div>
                <div class="info-item">
                    <span class="info-label">Última Atualização:</span>
                    <span class="info-value" id="lastUpdate">-</span>
                </div>
            </div>
        </div>

        <footer>
            <p>IoT Zipline Passenger Counter v1.0.0</p>
            <p class="footer-note">Atualização automática a cada 5 segundos</p>
        </footer>
    </div>

    <script src="/app.js"></script>
</body>
</html>
)rawliteral";
}

String WebServerManager::getCSS() {
    return R"rawliteral(
* {
    margin: 0;
    padding: 0;
    box-sizing: border-box;
}

body {
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    min-height: 100vh;
    padding: 20px;
}

.container {
    max-width: 1200px;
    margin: 0 auto;
    background: white;
    border-radius: 20px;
    box-shadow: 0 20px 60px rgba(0, 0, 0, 0.3);
    overflow: hidden;
}

header {
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    padding: 40px;
    text-align: center;
}

header h1 {
    font-size: 2.5em;
    margin-bottom: 10px;
}

.subtitle {
    font-size: 1.2em;
    opacity: 0.9;
}

.stats-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
    gap: 20px;
    padding: 40px;
}

.stat-card {
    background: linear-gradient(135deg, #f5f7fa 0%, #c3cfe2 100%);
    border-radius: 15px;
    padding: 25px;
    display: flex;
    align-items: center;
    gap: 20px;
    transition: transform 0.3s, box-shadow 0.3s;
}

.stat-card:hover {
    transform: translateY(-5px);
    box-shadow: 0 10px 25px rgba(0, 0, 0, 0.15);
}

.stat-icon {
    font-size: 3em;
}

.stat-content h3 {
    font-size: 0.9em;
    color: #666;
    margin-bottom: 8px;
    text-transform: uppercase;
    letter-spacing: 1px;
}

.stat-value {
    font-size: 2.5em;
    font-weight: bold;
    color: #667eea;
}

.network-status {
    margin: 40px;
    padding: 25px;
    background: linear-gradient(135deg, #f5f7fa 0%, #c3cfe2 100%);
    border-radius: 15px;
    border-left: 5px solid #667eea;
}

.network-indicator {
    display: flex;
    align-items: center;
    gap: 15px;
    margin-bottom: 20px;
    padding-bottom: 15px;
    border-bottom: 2px solid rgba(0,0,0,0.1);
}

.status-dot {
    width: 16px;
    height: 16px;
    border-radius: 50%;
    background: #ccc;
    animation: pulse 2s infinite;
}

.status-dot.connected {
    background: #4caf50;
}

.status-dot.disconnected {
    background: #f44336;
}

@keyframes pulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.5; }
}

.status-text {
    font-size: 1.2em;
    font-weight: bold;
    color: #333;
}

.network-details {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
    gap: 15px;
}

.network-item {
    display: flex;
    justify-content: space-between;
    padding: 10px 15px;
    background: white;
    border-radius: 8px;
}

.network-label {
    font-weight: bold;
    color: #666;
}

.network-value {
    color: #333;
    font-family: monospace;
}

.filter-section {
    padding: 40px;
    border-top: 2px solid #f0f0f0;
}

.filter-section h2 {
    margin-bottom: 20px;
    color: #333;
}

.filter-controls {
    display: flex;
    gap: 15px;
    flex-wrap: wrap;
}

.filter-controls select,
.filter-controls input {
    padding: 12px 20px;
    border: 2px solid #e0e0e0;
    border-radius: 8px;
    font-size: 1em;
    transition: border-color 0.3s;
}

.filter-controls select:focus,
.filter-controls input:focus {
    outline: none;
    border-color: #667eea;
}

.btn-primary {
    padding: 12px 30px;
    background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
    color: white;
    border: none;
    border-radius: 8px;
    font-size: 1em;
    font-weight: bold;
    cursor: pointer;
    transition: transform 0.2s, box-shadow 0.2s;
}

.btn-primary:hover {
    transform: translateY(-2px);
    box-shadow: 0 5px 15px rgba(102, 126, 234, 0.4);
}

.chart-container {
    padding: 40px;
    border-top: 2px solid #f0f0f0;
}

.info-section {
    padding: 40px;
    border-top: 2px solid #f0f0f0;
    background: #f8f9fa;
}

.info-section h3 {
    margin-bottom: 20px;
    color: #333;
}

.info-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
    gap: 15px;
}

.info-item {
    display: flex;
    justify-content: space-between;
    padding: 15px;
    background: white;
    border-radius: 8px;
    border-left: 4px solid #667eea;
}

.info-label {
    font-weight: bold;
    color: #666;
}

.info-value {
    color: #333;
}

footer {
    text-align: center;
    padding: 30px;
    background: #f8f9fa;
    color: #666;
    border-top: 2px solid #f0f0f0;
}

.footer-note {
    margin-top: 10px;
    font-size: 0.9em;
    opacity: 0.7;
}

@media (max-width: 768px) {
    header h1 {
        font-size: 1.8em;
    }
    
    .stats-grid {
        grid-template-columns: 1fr;
    }
    
    .filter-controls {
        flex-direction: column;
    }
    
    .filter-controls select,
    .filter-controls input,
    .btn-primary {
        width: 100%;
    }
}
)rawliteral";
}

String WebServerManager::getJavaScript() {
    return R"rawliteral(
let chart = null;

// Initialize on page load
document.addEventListener('DOMContentLoaded', function() {
    // Set default date to today
    const today = new Date().toISOString().split('T')[0];
    document.getElementById('dateFilter').value = today;
    
    // Initial load
    updateStats();
    updateChart();
    
    // Auto-refresh every 5 seconds
    setInterval(updateStats, 5000);
});

async function updateStats() {
    try {
        const response = await fetch('/api/stats');
        const data = await response.json();
        
        document.getElementById('totalCount').textContent = data.total_count.toLocaleString();
        document.getElementById('todayCount').textContent = data.today_count.toLocaleString();
        document.getElementById('syncedCount').textContent = data.synced_count.toLocaleString();
        document.getElementById('unsyncedCount').textContent = data.unsynced_count.toLocaleString();
        document.getElementById('deviceId').textContent = data.device_id;
        document.getElementById('cacheUsage').textContent = data.cache_usage.toFixed(1) + '%';
        document.getElementById('uptime').textContent = formatUptime(data.uptime);
        document.getElementById('lastUpdate').textContent = new Date().toLocaleTimeString();
        
        // Update network status
        const statusDot = document.getElementById('statusDot');
        const statusText = document.getElementById('statusText');
        const networkOperator = document.getElementById('networkOperator');
        const signalStrength = document.getElementById('signalStrength');
        const networkIP = document.getElementById('networkIP');
        
        if (data.network_connected) {
            statusDot.className = 'status-dot connected';
            statusText.textContent = '✅ Conectado à Internet 4G';
            networkOperator.textContent = data.network_operator || 'N/A';
            
            const signal = data.signal_strength;
            let signalText = signal + ' dBm';
            if (signal > -70) signalText += ' (🟢 Excelente)';
            else if (signal > -85) signalText += ' (🟡 Bom)';
            else if (signal > -100) signalText += ' (🟠 Fraco)';
            else signalText += ' (🔴 Muito Fraco)';
            signalStrength.textContent = signalText;
            
            networkIP.textContent = data.network_ip || 'N/A';
        } else {
            statusDot.className = 'status-dot disconnected';
            statusText.textContent = '❌ Desconectado da Internet 4G';
            networkOperator.textContent = 'Offline';
            signalStrength.textContent = 'N/A';
            networkIP.textContent = 'N/A';
        }
    } catch (error) {
        console.error('Error fetching stats:', error);
    }
}

async function updateChart() {
    const period = document.getElementById('periodFilter').value;
    const date = document.getElementById('dateFilter').value;
    
    try {
        const response = await fetch(`/api/counts?period=${period}&date=${date}`);
        const data = await response.json();
        
        const ctx = document.getElementById('countsChart').getContext('2d');
        
        if (chart) {
            chart.destroy();
        }
        
        chart = new Chart(ctx, {
            type: 'bar',
            data: {
                labels: data.labels,
                datasets: [{
                    label: 'Passageiros',
                    data: data.values,
                    backgroundColor: 'rgba(102, 126, 234, 0.8)',
                    borderColor: 'rgba(102, 126, 234, 1)',
                    borderWidth: 2,
                    borderRadius: 8
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: true,
                plugins: {
                    title: {
                        display: true,
                        text: data.title,
                        font: { size: 18, weight: 'bold' },
                        padding: 20
                    },
                    legend: {
                        display: false
                    }
                },
                scales: {
                    y: {
                        beginAtZero: true,
                        ticks: {
                            precision: 0
                        }
                    }
                }
            }
        });
    } catch (error) {
        console.error('Error fetching chart data:', error);
    }
}

function formatUptime(seconds) {
    const days = Math.floor(seconds / 86400);
    const hours = Math.floor((seconds % 86400) / 3600);
    const minutes = Math.floor((seconds % 3600) / 60);
    
    if (days > 0) {
        return `${days}d ${hours}h ${minutes}m`;
    } else if (hours > 0) {
        return `${hours}h ${minutes}m`;
    } else {
        return `${minutes}m`;
    }
}
)rawliteral";
}

String WebServerManager::getStatsJSON() {
    uint32_t total, synced, unsynced;
    float cacheUsage;
    dataManagerRef.getStats(total, synced, unsynced, cacheUsage);

    StaticJsonDocument<512> doc;
    doc["device_id"] = DEVICE_ID;
    doc["total_count"] = total;
    doc["today_count"] = 0; // TODO: Implement today's count
    doc["synced_count"] = synced;
    doc["unsynced_count"] = unsynced;
    doc["cache_usage"] = cacheUsage;
    doc["uptime"] = millis() / 1000;
    
    // Add 4G connectivity information
    doc["network_connected"] = connectivityRef.isConnected();
    doc["network_ip"] = connectivityRef.getIPAddress();
    doc["network_operator"] = connectivityRef.getOperatorName();
    doc["signal_strength"] = connectivityRef.getSignalStrength();
    
    String output;
    serializeJson(doc, output);
    return output;
}

String WebServerManager::getCountsByPeriod(const String& period, const String& date) {
    DynamicJsonDocument doc(4096);
    JsonArray labels = doc.createNestedArray("labels");
    JsonArray values = doc.createNestedArray("values");
    
    // Parse date (format: YYYY-MM-DD)
    int year = 2026, month = 2, day = 4;
    if (date.length() >= 10) {
        year = date.substring(0, 4).toInt();
        month = date.substring(5, 7).toInt();
        day = date.substring(8, 10).toInt();
    }
    
    if (period == "day") {
        doc["title"] = "Passageiros por Hora - " + date;
        for (int hour = 0; hour < 24; hour++) {
            labels.add(String(hour) + "h");
            values.add(random(0, 20)); // TODO: Real data
        }
    } else if (period == "week") {
        doc["title"] = "Passageiros por Dia - Semana";
        String days[] = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"};
        for (int i = 0; i < 7; i++) {
            labels.add(days[i]);
            values.add(random(0, 100)); // TODO: Real data
        }
    } else if (period == "month") {
        doc["title"] = "Passageiros por Dia - Mês";
        int daysInMonth = 30; // Simplified
        for (int d = 1; d <= daysInMonth; d++) {
            labels.add(String(d));
            values.add(random(0, 150)); // TODO: Real data
        }
    } else if (period == "year") {
        doc["title"] = "Passageiros por Mês - Ano";
        String months[] = {"Jan", "Fev", "Mar", "Abr", "Mai", "Jun", 
                          "Jul", "Ago", "Set", "Out", "Nov", "Dez"};
        for (int m = 0; m < 12; m++) {
            labels.add(months[m]);
            values.add(random(0, 1000)); // TODO: Real data
        }
    }
    
    String output;
    serializeJson(doc, output);
    return output;
}

int WebServerManager::getCountsForDay(int year, int month, int day) {
    // TODO: Implement real count calculation based on timestamp
    // This requires storing actual timestamps and filtering by date
    return 0;
}
