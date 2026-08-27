#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP8266 Wi-Fi Turbo Repeater</title>
    <style>
        :root {
            --bg: #0b1120;
            --card: #1e293b;
            --card-sub: #0f172a;
            --border: #334155;
            --text: #f8fafc;
            --text-dim: #94a3b8;
            --primary: #3b82f6;
            --primary-hover: #2563eb;
            --success: #10b981;
            --warning: #f59e0b;
            --danger: #ef4444;
        }
        * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
        body { background-color: var(--bg); color: var(--text); padding: 16px; display: flex; justify-content: center; min-height: 100vh; }
        .container { width: 100%; max-width: 500px; }
        .header { text-align: center; margin-bottom: 20px; }
        .header h1 { font-size: 1.4rem; font-weight: 700; color: #fff; margin-bottom: 4px; display: flex; align-items: center; justify-content: center; gap: 8px; }
        .header p { color: var(--text-dim); font-size: 0.825rem; }
        .card { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 18px; margin-bottom: 14px; box-shadow: 0 4px 6px -1px rgba(0,0,0,0.3); }
        .card-title { font-size: 1rem; font-weight: 600; margin-bottom: 12px; display: flex; justify-content: space-between; align-items: center; }
        .badge { font-size: 0.725rem; padding: 3px 8px; border-radius: 9999px; font-weight: 600; }
        .badge-success { background: rgba(16,185,129,0.2); color: var(--success); }
        .badge-warning { background: rgba(245,158,11,0.2); color: var(--warning); }
        .stat-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
        .stat-item { background: var(--card-sub); padding: 10px; border-radius: 8px; border: 1px solid var(--border); }
        .stat-label { font-size: 0.7rem; color: var(--text-dim); margin-bottom: 3px; }
        .stat-val { font-size: 0.9rem; font-weight: 600; word-break: break-all; }
        .form-group { margin-bottom: 14px; }
        label { display: block; font-size: 0.825rem; font-weight: 500; margin-bottom: 5px; color: var(--text); }
        .input-wrapper { position: relative; display: flex; align-items: center; }
        select, input { width: 100%; padding: 10px 12px; border-radius: 8px; background: var(--card-sub); border: 1px solid var(--border); color: #fff; font-size: 0.875rem; outline: none; transition: border-color 0.2s; }
        select:focus, input:focus { border-color: var(--primary); }
        .eye-btn { position: absolute; right: 10px; background: none; border: none; color: var(--text-dim); cursor: pointer; padding: 4px; display: flex; align-items: center; }
        .eye-btn:hover { color: #fff; }
        .hint { font-size: 0.725rem; color: var(--text-dim); margin-top: 3px; }
        button.btn-main { width: 100%; padding: 12px; background: var(--primary); color: #fff; border: none; border-radius: 8px; font-weight: 600; font-size: 0.925rem; cursor: pointer; transition: background 0.2s; display: flex; justify-content: center; align-items: center; gap: 8px; }
        button.btn-main:hover { background: var(--primary-hover); }
        button.btn-outline { width: 100%; padding: 10px; background: transparent; border: 1px solid var(--border); color: var(--text); border-radius: 8px; font-weight: 500; font-size: 0.85rem; cursor: pointer; margin-top: 8px; }
        button.btn-outline:hover { background: rgba(255,255,255,0.05); }
        button.btn-danger { width: 100%; padding: 10px; background: rgba(239,68,68,0.15); border: 1px solid var(--danger); color: #fca5a5; border-radius: 8px; font-weight: 500; font-size: 0.85rem; cursor: pointer; margin-top: 8px; }
        button.btn-danger:hover { background: var(--danger); color: #fff; }
        .scan-btn { width: auto; padding: 5px 10px; font-size: 0.75rem; background: #334155; color: #fff; border: none; border-radius: 6px; cursor: pointer; }
        .scan-btn:hover { background: #475569; }
        .spinner { border: 2px solid rgba(255,255,255,0.3); border-radius: 50%; border-top: 2px solid #fff; width: 14px; height: 14px; animation: spin 0.8s linear infinite; display: inline-block; }
        @keyframes spin { 0% { transform: rotate(0deg); } 100% { transform: rotate(360deg); } }
        .alert { padding: 12px; border-radius: 8px; margin-bottom: 12px; font-size: 0.825rem; display: none; }
        .alert-info { background: rgba(59,130,246,0.15); border: 1px solid var(--primary); color: #93c5fd; }
        .alert-success { background: rgba(16,185,129,0.15); border: 1px solid var(--success); color: #6ee7b7; }
    </style>
</head>
<body>
<div class="container">
    <div class="header">
        <h1>
            <svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="#3b82f6" stroke-width="2.5"><path d="M5 12.55a11 11 0 0 1 14.08 0"></path><path d="M1.42 9a16 16 0 0 1 21.16 0"></path><path d="M8.53 16.11a6 6 0 0 1 6.95 0"></path><line x1="12" y1="20" x2="12.01" y2="20"></line></svg>
            Wi-Fi Turbo Repeater
        </h1>
        <p>160MHz L3 NAT Engine &bull; Zero-Sleep RF</p>
    </div>

    <!-- Status Card -->
    <div class="card">
        <div class="card-title">
            <span>Estado del Enlace</span>
            <span id="status-badge" class="badge badge-warning">Cargando...</span>
        </div>
        <div class="stat-grid">
            <div class="stat-item">
                <div class="stat-label">Red Hogar (WAN)</div>
                <div id="stat-sta-ssid" class="stat-val">---</div>
            </div>
            <div class="stat-item">
                <div class="stat-label">IP Asignada (WAN)</div>
                <div id="stat-sta-ip" class="stat-val">---</div>
            </div>
            <div class="stat-item">
                <div class="stat-label">Señal Wi-Fi (RSSI)</div>
                <div id="stat-rssi" class="stat-val">---</div>
            </div>
            <div class="stat-item">
                <div class="stat-label">Dispositivos Conectados</div>
                <div id="stat-clients" class="stat-val">---</div>
            </div>
        </div>
    </div>

    <!-- Configuration Form -->
    <div class="card">
        <div class="card-title">
            <span>Configuración Wi-Fi</span>
            <button class="scan-btn" onclick="scanNetworks()" id="scan-btn">Escanear Redes</button>
        </div>

        <div id="alert-box" class="alert"></div>

        <form id="config-form" onsubmit="saveConfig(event)">
            <div class="form-group">
                <label for="sta_ssid">1. Red Wi-Fi de Origen (Router Principal)</label>
                <select id="sta_ssid_select" onchange="onSsidSelect(this.value)">
                    <option value="">-- Buscando redes... --</option>
                </select>
                <input type="text" id="sta_ssid" name="sta_ssid" placeholder="Nombre de red (SSID)" required style="margin-top: 6px;">
            </div>

            <div class="form-group">
                <label for="sta_pass">Contraseña de la Red de Origen</label>
                <div class="input-wrapper">
                    <input type="password" id="sta_pass" name="sta_pass" placeholder="Clave del Wi-Fi">
                    <button type="button" class="eye-btn" onclick="togglePass('sta_pass')">👁️</button>
                </div>
            </div>

            <hr style="border: 0; border-top: 1px solid var(--border); margin: 14px 0;">

            <div class="form-group">
                <label for="ap_ssid">2. Nombre de la Red Repetida (Extender SSID)</label>
                <input type="text" id="ap_ssid" name="ap_ssid" placeholder="Ej: MiCasa_EXT" required>
                <div class="hint">Nombre del Wi-Fi que emitirá el repetidor.</div>
            </div>

            <div class="form-group">
                <label for="ap_pass">Contraseña de la Red Repetida</label>
                <div class="input-wrapper">
                    <input type="password" id="ap_pass" name="ap_pass" placeholder="Mínimo 8 caracteres (vacío = abierta)">
                    <button type="button" class="eye-btn" onclick="togglePass('ap_pass')">👁️</button>
                </div>
                <div class="hint">Dejar vacío para red abierta o mínimo 8 caracteres para WPA2.</div>
            </div>

            <button type="submit" class="btn-main" id="save-btn">Guardar y Conectar</button>
            <button type="button" class="btn-outline" onclick="rebootDevice()">Reiniciar Dispositivo</button>
            <button type="button" class="btn-danger" onclick="resetConfig()">Restaurar de Fábrica</button>
        </form>
    </div>
</div>

<script>
function showAlert(text, type='alert-info') {
    const box = document.getElementById('alert-box');
    box.className = 'alert ' + type;
    box.innerText = text;
    box.style.display = 'block';
}

function togglePass(id) {
    const input = document.getElementById(id);
    input.type = input.type === 'password' ? 'text' : 'password';
}

function updateStatus() {
    fetch('/status')
        .then(r => r.json())
        .then(data => {
            document.getElementById('stat-sta-ssid').innerText = data.sta_ssid || 'No configurada';
            document.getElementById('stat-sta-ip').innerText = data.sta_ip || '0.0.0.0';
            document.getElementById('stat-rssi').innerText = data.sta_connected ? `${data.rssi} dBm (${data.signal_pct}%)` : 'Desconectado';
            document.getElementById('stat-clients').innerText = data.ap_clients + ' dispositivo(s)';
            
            const badge = document.getElementById('status-badge');
            if (data.sta_connected) {
                badge.innerText = 'Enrutando NAT (Online)';
                badge.className = 'badge badge-success';
            } else {
                badge.innerText = 'Modo Configuración';
                badge.className = 'badge badge-warning';
            }
        })
        .catch(e => console.error(e));
}

function scanNetworks() {
    const btn = document.getElementById('scan-btn');
    btn.innerHTML = '<span class="spinner"></span> Escaneando...';
    btn.disabled = true;

    fetch('/scan')
        .then(r => r.json())
        .then(networks => {
            const select = document.getElementById('sta_ssid_select');
            select.innerHTML = '<option value="">-- Selecciona una red detectada --</option>';
            networks.forEach(net => {
                const opt = document.createElement('option');
                opt.value = net.ssid;
                opt.innerText = `${net.ssid} (${net.rssi} dBm ${net.enc ? '🔒' : '🔓'})`;
                select.appendChild(opt);
            });
            btn.innerText = 'Escanear Redes';
            btn.disabled = false;
        })
        .catch(e => {
            btn.innerText = 'Escanear Redes';
            btn.disabled = false;
        });
}

function onSsidSelect(ssid) {
    if (!ssid) return;
    document.getElementById('sta_ssid').value = ssid;
    const apInput = document.getElementById('ap_ssid');
    if (!apInput.value || apInput.value.endsWith('_EXT')) {
        apInput.value = ssid + '_EXT';
    }
}

function saveConfig(e) {
    e.preventDefault();
    const saveBtn = document.getElementById('save-btn');
    saveBtn.innerHTML = '<span class="spinner"></span> Guardando y Conectando...';
    saveBtn.disabled = true;

    const data = {
        sta_ssid: document.getElementById('sta_ssid').value,
        sta_pass: document.getElementById('sta_pass').value,
        ap_ssid: document.getElementById('ap_ssid').value,
        ap_pass: document.getElementById('ap_pass').value
    };

    fetch('/save', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(data)
    })
    .then(r => r.text())
    .then(res => {
        showAlert('Configuración guardada con éxito. El chip se está reiniciando para conectarse a tu router...', 'alert-success');
    })
    .catch(err => {
        showAlert('Configuración enviada. Reiniciando...', 'alert-success');
    });
}

function rebootDevice() {
    if (confirm('¿Deseas reiniciar el ESP8266?')) {
        fetch('/reboot', { method: 'POST' });
        showAlert('Reiniciando...', 'alert-info');
    }
}

function resetConfig() {
    if (confirm('¿Deseas borrar toda la configuración y volver al modo inicial?')) {
        fetch('/reset', { method: 'POST' })
            .then(() => showAlert('Configuración borrada. Reiniciando...', 'alert-info'));
    }
}

updateStatus();
setInterval(updateStatus, 3000);
scanNetworks();
</script>
</body>
</html>
)rawliteral";
