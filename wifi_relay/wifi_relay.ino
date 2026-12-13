/*
 * ============================================================================
 *  FireBeetle ESP32 (DFR0478) + Gravity Digital 10A Relay (DFR0473)
 *  Wi-Fi relay controller with Arabic web UI, setup portal and REST API.
 * ----------------------------------------------------------------------------
 *  Wiring (Gravity 3-pin cable: black = GND, red = VCC, green = signal):
 *
 *      Relay  -   ---->  FireBeetle  GND
 *      Relay  +   ---->  FireBeetle  3V3
 *      Relay  D   ---->  FireBeetle  D7   (GPIO13)
 *
 *  SAFETY: the DFR0473 contacts are rated 35 VAC / 30 VDC, 10 A max.
 *  NEVER connect it to 110/230 V mains. Use low-voltage loads only
 *  (12 V / 24 V LED strips, pumps, valves, solenoids, fans...).
 * ----------------------------------------------------------------------------
 *  Web UI:   http://relay.local      (mDNS, same Wi-Fi network)
 *            http://<device-ip>/
 *  Setup:    first boot / no saved Wi-Fi -> AP "FireBeetle-Relay" / relay12345
 *            then open http://192.168.4.1
 *
 *  API (all under the same Basic-auth when WEB_PASS is set):
 *    GET  /api/state                 -> JSON with current status
 *    POST /api/relay?state=on|off|toggle
 *    POST /api/pulse?seconds=10      -> ON for N seconds (1..3600)
 *    POST /api/timer?minutes=30      -> auto-off timer, 0 = disabled
 *    POST /api/name   (value=...)    -> rename the device
 *    GET  /api/scan                  -> JSON list of Wi-Fi networks
 *    POST /api/wifi   (ssid=, pass=) -> save credentials and reboot
 *    POST /api/forget                -> erase credentials and reboot
 *    GET/POST /api/bridge?on=1|0&baud=115200&persist=1|0
 *                                    -> USB-TTL bridge on/off; persist = start
 *                                       automatically after every reboot
 *
 *  Serial console @115200 baud: on | off | toggle | status |
 *                               pulse <sec> | timer <min> |
 *                               bridge [baud] | bridge off | forget | restart
 *  The same command set is available in the web UI ("أوامر الجهاز" card) and
 *  every command's output is shown there; no serial console needed.
 *
 *  Telnet console (optional, same commands) on port 23 when connected as a
 *  station; password TELNET_PASS. Plain text, so use it on your LAN/VPN only.
 *  Set ENABLE_TELNET 0 to disable.
 *
 *  USB-UART bridge (optional): use the board as a USB-TTL adapter for a
 *  router/modem console while the relay switches its power.
 *      router TX  -> D2 (GPIO25)      router GND -> GND
 *      router RX  -> D3 (GPIO26)      router VCC -> not connected
 *  Use 3.3V TTL only. 5V needs a divider; RS-232 (+/-12V) will damage the board.
 *  Command: bridge [baud]   (default 115200; the USB side stays at 115200)
 *  Exit:    Ctrl+] on the USB console, or "bridge off" over Telnet.
 *
 *  SSH: not possible on a bare ESP32 (no OS, no room for a real SSH stack).
 *  Use an SSH tunnel from a PC/server to reach the telnet port securely.
 *
 *  No external libraries: WiFi, WebServer, ESPmDNS, DNSServer and Preferences
 *  ship with the ESP32 Arduino core.
 * ============================================================================
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <Preferences.h>

// ============================ User settings ================================

#define RELAY_PIN          13     // FireBeetle silk "D7" = GPIO13
#define RELAY_ACTIVE_HIGH  1      // DFR0473: HIGH = relay ON, LOW = OFF
#define USE_STATUS_LED     1      // onboard LED: slow blink = setup AP mode
#define STATUS_LED         LED_BUILTIN   // FireBeetle D9 = GPIO2

static const char *AP_SSID  = "FireBeetle-Relay";   // setup network name
static const char *AP_PASS  = "relay12345";         // min 8 characters
static const char *HOST_NAME = "relay";             // http://relay.local
static const char *WEB_USER = "admin";
static const char *WEB_PASS = "relay1234";          // set "" to disable login

// Telnet console: same commands as the serial console, LAN/VPN only.
#define ENABLE_TELNET 1
#define TELNET_PORT   23
static const char *TELNET_PASS = "relay1234";       // "" disables telnet; CHANGE IT

// USB-UART bridge: use the board as a USB-TTL adapter for a router console.
// Router side = UART2 on D2/D3; USB side = UART0 (CH340) stays at 115200.
// Wiring: router TX -> D2, router RX -> D3 (optional), router GND -> GND.
// 3.3V TTL only! A 5V TX needs a divider; RS-232 (+/-12V) destroys the board.
#define ENABLE_UART_BRIDGE 1
#define BRIDGE_RX_PIN      25     // FireBeetle D2 = GPIO25  <- router TX
#define BRIDGE_TX_PIN      26     // FireBeetle D3 = GPIO26  -> router RX
#define BRIDGE_BAUD        115200 // default router console baud
#define BRIDGE_EXIT_CHAR   0x1D   // Ctrl+] on the USB console exits bridge mode

// ===========================================================================

// --------------------------- Web page (Arabic) -----------------------------
static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="ar" dir="rtl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#0a0f1e">
<title>مفتاح الريليه</title>
<style>
  :root{
    --bg:#0a0f1e; --card:#141c31; --line:#ffffff14; --txt:#e9efff;
    --muted:#93a3c6; --green:#22c55e; --red:#ef4444; --blue:#3b82f6;
  }
  *{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
  body{margin:0;padding:18px 14px 32px;min-height:100vh;color:var(--txt);
    font-family:system-ui,"Segoe UI",Tahoma,Arial,sans-serif;
    background:radial-gradient(900px 500px at 85% -10%,#1d2f5c,transparent 60%),var(--bg);
    display:flex;justify-content:center}
  main{width:100%;max-width:460px}
  header{display:flex;align-items:center;gap:10px;margin:4px 2px 16px;font-weight:600}
  header .grow{flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
  .dot{width:11px;height:11px;border-radius:50%;background:#64748b;flex:0 0 auto}
  .dot.ok{background:var(--green);box-shadow:0 0 12px #22c55e88}
  .dot.bad{background:var(--red);box-shadow:0 0 12px #ef444488}
  .card{background:linear-gradient(180deg,#17203a,#111931);border:1px solid var(--line);
    border-radius:20px;padding:18px;margin-bottom:14px;box-shadow:0 12px 34px #0006}
  .power{display:block;width:158px;height:158px;margin:6px auto 14px;border-radius:50%;
    border:2px solid #ffffff18;background:#1c2743;color:#9fb0d4;cursor:pointer;
    font:700 30px/1 inherit;transition:.25s}
  .power:active{transform:scale(.96)}
  body[data-on="true"] .power{background:radial-gradient(circle at 50% 30%,#4ade80,#15803d);
    color:#04170b;border-color:#4ade8066;box-shadow:0 0 46px #10b98166}
  .state{text-align:center;font-size:15px;color:var(--muted);line-height:1.7}
  .state b{color:var(--txt)}
  .chips{display:flex;flex-wrap:wrap;gap:8px;justify-content:center;margin-top:10px}
  .chip{font-size:12px;color:var(--muted);background:#ffffff0a;border:1px solid var(--line);
    border-radius:999px;padding:5px 10px}
  .title{font-size:13px;color:var(--muted);margin:0 0 12px}
  .row{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin-bottom:10px}
  .row label{flex:1 1 180px;font-size:13px;color:var(--muted)}
  input,select{background:#0c1324;color:var(--txt);border:1px solid #ffffff1f;border-radius:12px;
    padding:11px 12px;font:inherit;font-size:14px;min-width:0}
  input[type=number]{width:92px}
  input[type=checkbox]{accent-color:var(--blue);width:18px;height:18px;min-width:18px;margin:0}
  input:focus,select:focus{outline:none;border-color:var(--blue)}
  .switch{display:flex;align-items:center;gap:10px;flex:1 1 100%;font-size:13px;
    color:var(--muted);cursor:pointer;margin:2px 0 10px}
  button.act{background:#24314f;color:var(--txt);border:1px solid #ffffff1a;border-radius:12px;
    padding:11px 16px;font:inherit;font-size:14px;cursor:pointer;transition:.15s}
  button.act:active{transform:scale(.97)}
  button.act.primary{background:linear-gradient(180deg,#3b82f6,#2563eb);border-color:#60a5fa55}
  button.act.danger{background:#3a1620;color:#fca5a5;border-color:#ef444455}
  summary{cursor:pointer;font-weight:600;font-size:15px}
  details[open] summary{margin-bottom:14px}
  form{margin:0}
  hr{border:0;border-top:1px solid var(--line);margin:14px 0}
  .hint{font-size:12px;color:var(--muted);line-height:1.7;margin-top:10px}
  .meta{font-size:12px;color:#6c7ea3;text-align:center;line-height:1.9;margin-top:6px}
  .msg{font-size:13px;color:#93c5fd;min-height:18px;margin-top:8px}
  .cmd{display:grid;grid-template-columns:auto 1fr auto;gap:8px 10px;align-items:center;
    padding:9px 0;border-bottom:1px solid var(--line);font-size:13px}
  .cmd:last-of-type{border-bottom:0}
  .cmd code{background:#0c1324;border:1px solid var(--line);border-radius:8px;padding:3px 7px;
    font-size:12px;color:#93c5fd;direction:ltr;white-space:nowrap;justify-self:start}
  .cmd span{color:var(--muted);line-height:1.6}
  .cmd input{width:78px;padding:8px 10px}
  .note{font-size:12px;color:#64748b;white-space:nowrap}
  .cmd .act{padding:8px 12px}
  pre.out{background:#0b1120;border:1px solid var(--line);border-radius:12px;padding:10px;
    font-size:12px;line-height:1.6;color:#cbd5e1;max-height:190px;overflow:auto;
    white-space:pre-wrap;direction:ltr;text-align:left;margin:12px 0 0}
</style>
</head>
<body>
<main>
  <header>
    <span class="dot" id="dot"></span>
    <span class="grow" id="hname">مفتاح الريليه</span>
    <span style="font-size:12px;color:var(--muted)" id="hconn">…</span>
  </header>

  <section class="card">
    <button class="power" id="power">تشغيل</button>
    <div class="state" id="stateText">جارٍ التحميل…</div>
    <div class="chips">
      <span class="chip" id="chipIp">—</span>
      <span class="chip" id="chipRssi">—</span>
      <span class="chip" id="chipTimer">—</span>
    </div>
  </section>

  <section class="card">
    <p class="title">مؤقتات</p>
    <div class="row">
      <label for="autoMin">إيقاف تلقائي بعد (دقيقة، 0 = معطّل)</label>
      <input id="autoMin" type="number" min="0" max="1440" value="0" inputmode="numeric">
      <button class="act" id="saveAuto">حفظ</button>
    </div>
    <div class="row">
      <label for="pulseSec">تشغيل مؤقت لـ (ثانية)</label>
      <input id="pulseSec" type="number" min="1" max="3600" value="10" inputmode="numeric">
      <button class="act primary" id="pulseBtn">تشغيل الآن</button>
    </div>
    <div class="hint">المؤقت يعمل داخل الجهاز نفسه، ويستمر حتى لو أُغلق المتصفح أو انقطع الهاتف.</div>
  </section>

  <section class="card">
    <p class="title">جسر USB ↔ الراوتر (USB-TTL)</p>
    <div class="row">
      <label for="bridgeBaudSel">سرعة منفذ الراوتر</label>
      <select id="bridgeBaudSel">
        <option value="9600">9600</option>
        <option value="19200">19200</option>
        <option value="38400">38400</option>
        <option value="57600">57600</option>
        <option value="115200" selected>115200</option>
        <option value="230400">230400</option>
        <option value="460800">460800</option>
        <option value="921600">921600</option>
      </select>
    </div>
    <div class="row">
      <button class="act primary" id="bridgeBtn" style="flex:1 1 100%">تشغيل الجسر</button>
    </div>
    <label class="switch" for="bridgeAuto">
      <input type="checkbox" id="bridgeAuto">
      <span>ربط دائم — يبدأ الجسر تلقائيًا بعد كل إعادة تشغيل</span>
    </label>
    <div class="chips"><span class="chip" id="chipBridge">الجسر: —</span></div>
    <div class="hint">
      <b>القراءة فقط:</b> TX الراوتر → <b>D2</b> وGND → <b>GND</b>
      (أضف RX → <b>D3</b> فقط إن أردت الكتابة إلى الراوتر).
      جهة USB تبقى على <b>115200</b> دائمًا، والتحكم بالريليه يبقى يعمل
      من هذه الصفحة أثناء الجسر. استخدم 3.3V فقط ولا توصّل VCC.
    </div>
    <div class="msg" id="bridgeMsg"></div>
  </section>

  <section class="card">
    <p class="title">أوامر الجهاز — نفس أوامر Serial/Telnet</p>

    <div class="cmd"><code>on</code><span>تشغيل الريليه فورًا.</span>
      <button class="act" data-cmd="on">تنفيذ</button></div>
    <div class="cmd"><code>off</code><span>إيقاف الريليه فورًا.</span>
      <button class="act" data-cmd="off">تنفيذ</button></div>
    <div class="cmd"><code>toggle</code><span>عكس الحالة الحالية (تشغيل ↔ إيقاف).</span>
      <button class="act" data-cmd="toggle">تنفيذ</button></div>
    <div class="cmd"><code>status</code><span>الحالة الكاملة: الاسم، الوضع، IP، الإشارة، المؤقت، الجسر.</span>
      <button class="act" data-cmd="status">عرض</button></div>

    <div class="cmd">
      <code>pulse &lt;sec&gt;</code><span>تشغيل الريليه لعدد ثوانٍ (1–3600) ثم إيقافه تلقائيًا.</span>
      <div class="row" style="margin:0;gap:6px">
        <input id="cmdPulseSec" type="number" min="1" max="3600" value="10" inputmode="numeric">
        <button class="act" id="cmdPulse">تنفيذ</button>
      </div>
    </div>
    <div class="cmd">
      <code>timer &lt;min&gt;</code><span>إيقاف تلقائي بعد N دقيقة من التشغيل (0 = إلغاء).</span>
      <div class="row" style="margin:0;gap:6px">
        <input id="cmdTimerMin" type="number" min="0" max="1440" value="0" inputmode="numeric">
        <button class="act" id="cmdTimer">تنفيذ</button>
      </div>
    </div>

    <div class="cmd"><code>bridge [baud]</code><span>تشغيل جسر USB-TTL للراوتر مع ربط دائم — من بطاقة الجسر أعلاه.</span>
      <span class="note">↑</span></div>
    <div class="cmd"><code>bridge off</code><span>إيقاف الجسر وإلغاء البدء التلقائي — من بطاقة الجسر أعلاه.</span>
      <span class="note">↑</span></div>

    <div class="cmd"><code>forget</code><span>حذف بيانات Wi-Fi والعودة لوضع الإعداد (يعيد التشغيل).</span>
      <button class="act danger" id="cmdForget">تنفيذ</button></div>
    <div class="cmd"><code>restart</code><span>إعادة تشغيل اللوحة مع الحفاظ على كل الإعدادات.</span>
      <button class="act danger" id="cmdRestart">تنفيذ</button></div>

    <div class="row" style="margin-top:14px">
      <input id="cmdIn" placeholder="اكتب أي أمر، مثل: pulse 5" autocomplete="off" style="flex:1 1 100%">
      <button class="act primary" id="cmdSend" style="flex:1 1 100%">تنفيذ الأمر</button>
    </div>
    <pre class="out" id="cmdOut">— لم يُنفَّذ أي أمر بعد —</pre>
    <div class="hint">
      هذه نفس الأوامر المتاحة على المنفذ التسلسلي (115200) وعلى Telnet، وتظهر نتيجة كل
      أمر هنا مباشرة. الأوامر <b>on / off / toggle / pulse / timer / status</b> آمنة،
      أما <b>forget / restart</b> فتعيد تشغيل الجهاز.
    </div>
  </section>

  <details class="card">
    <summary>الإعدادات والشبكة</summary>

    <form id="wifiForm">
      <div class="row">
        <select id="ssidSel" style="flex:1"><option value="">— اختر شبكة —</option></select>
        <button class="act" type="button" id="scanBtn">بحث</button>
      </div>
      <div class="row">
        <input id="ssidIn" placeholder="أو اكتب اسم الشبكة (SSID)" autocomplete="off" style="flex:1 1 100%">
      </div>
      <div class="row">
        <input id="passIn" type="password" placeholder="كلمة مرور Wi-Fi (فارغة = شبكة مفتوحة)" autocomplete="new-password" style="flex:1 1 100%">
      </div>
      <div class="row">
        <button class="act primary" type="submit" style="flex:1">حفظ الشبكة وإعادة التشغيل</button>
      </div>
      <div class="msg" id="wifiMsg"></div>
    </form>

    <hr>

    <form id="nameForm" class="row">
      <label for="nameIn">اسم الجهاز</label>
      <input id="nameIn" maxlength="32" style="flex:1">
      <button class="act" type="submit">حفظ</button>
    </form>

    <button class="act danger" id="forgetBtn" style="width:100%;margin-top:12px">
      نسيان شبكة Wi-Fi والعودة لوضع الإعداد
    </button>
    <div class="hint">
      إذا لم يتصل الجهاز بالشبكة بعد الحفظ، سيعود تلقائيًا لوضع الإعداد
      (شبكة <b>FireBeetle-Relay</b> ثم <b>192.168.4.1</b>).
    </div>
  </details>

  <p class="meta" id="meta"></p>
</main>

<script>
const $ = id => document.getElementById(id);
let S = null, busy = false;

async function api(path, opt) {
  const r = await fetch(path, Object.assign({cache: "no-store"}, opt || {}));
  if (!r.ok) throw new Error("HTTP " + r.status);
  return r.json();
}
const two = n => String(n).padStart(2, "0");
function hms(sec) {
  sec = Math.max(0, Math.round(sec));
  const h = Math.floor(sec / 3600), m = Math.floor((sec % 3600) / 60), s = sec % 60;
  return (h ? h + ":" : "") + two(m) + ":" + two(s);
}
function render(s) {
  S = s;
  document.body.dataset.on = s.on ? "true" : "false";
  $("power").textContent = s.on ? "إيقاف" : "تشغيل";
  $("hname").textContent = s.name;
  $("dot").className = "dot " + (s.connected ? "ok" : "bad");
  $("hconn").textContent = s.connected ? s.ssid : (s.mode === "ap" ? "وضع الإعداد" : "غير متصل");

  if (s.mode === "ap") {
    $("stateText").innerHTML = "وضع الإعداد: اتصل بشبكة <b>" + s.apSsid +
      "</b> ثم افتح <b>" + s.ip + "</b>";
  } else if (!s.connected) {
    $("stateText").innerHTML = "الجهاز غير متصل بالشبكة";
  } else {
    $("stateText").innerHTML = s.on ? "الريليه يعمل الآن" : "الريليه متوقف";
    if (s.on && s.remaining > 0) $("stateText").innerHTML += " — يتبقى <b>" + hms(s.remaining) + "</b>";
  }
  $("chipIp").textContent = s.ip || "—";
  $("chipRssi").textContent = s.connected ? ("الإشارة " + s.rssi + " dBm") : "—";
  $("chipTimer").textContent = s.autoOffMin > 0 ? ("إيقاف تلقائي " + s.autoOffMin + " د") : "بدون مؤقت";

  const bOn = !!s.bridge, bAuto = !!s.bridgeAuto;
  $("bridgeBtn").textContent = bOn ? "إيقاف الجسر" : "تشغيل الجسر";
  $("bridgeBtn").className = "act " + (bOn ? "danger" : "primary");
  $("bridgeBtn").style.flex = "1 1 100%";
  $("bridgeAuto").checked = bAuto;
  $("chipBridge").textContent = "الجسر: " + (bOn ? "يعمل" : "متوقف") +
    (bOn ? " (" + (s.bridgeBaud || 115200) + ")" : "") + (bAuto ? " • دائم" : " • مؤقت");
  if (s.bridgeBaud && document.activeElement !== $("bridgeBaudSel")) {
    const v = String(s.bridgeBaud);
    if ([...$("bridgeBaudSel").options].some(o => o.value === v)) $("bridgeBaudSel").value = v;
  }

  $("meta").textContent = "مدة التشغيل " + hms(s.uptime) + " • " + s.name + " • FireBeetle ESP32 + DFR0473";

  if (document.activeElement !== $("autoMin")) $("autoMin").value = s.autoOffMin;
  if (document.activeElement !== $("nameIn")) $("nameIn").value = s.name;
  if (document.activeElement !== $("ssidIn") && !$("ssidIn").value) $("ssidIn").value = s.ssid || "";
}
async function refresh() {
  try {
    render(await api("/api/state"));
  } catch (e) {
    $("dot").className = "dot bad";
    $("hconn").textContent = "انقطع الاتصال";
  }
}
async function act(path) {
  if (busy) return;
  busy = true;
  $("power").disabled = true;
  try {
    await api(path, {method: "POST"});
  } catch (e) {
    alert("فشل الطلب: " + e.message);
  }
  busy = false;
  $("power").disabled = false;
  refresh();
}

$("power").onclick = () => act("/api/relay?state=toggle");
$("saveAuto").onclick = () => act("/api/timer?minutes=" + (parseInt($("autoMin").value, 10) || 0));
$("pulseBtn").onclick = () => {
  const v = Math.max(1, Math.min(3600, parseInt($("pulseSec").value, 10) || 10));
  act("/api/pulse?seconds=" + v);
};
async function bridgeCall(q) {
  $("bridgeMsg").textContent = "جارٍ التنفيذ…";
  try {
    const d = await api("/api/bridge?" + q, {method: "POST"});
    $("bridgeMsg").textContent = (d.bridge ? "الجسر يعمل على " + d.baud + " بود" : "الجسر متوقف") +
      (d.auto ? " — ربط دائم" : " — ربط مؤقت");
  } catch (e) {
    $("bridgeMsg").textContent = "فشل: " + e.message;
  }
  refresh();
}
$("bridgeBtn").onclick = () => {
  const on = !(S && S.bridge);
  const baud = parseInt($("bridgeBaudSel").value, 10) || 115200;
  if (on && !confirm("سيحوّل الجسر منفذ USB إلى بيانات الراوتر الخام. متابعة؟")) return;
  bridgeCall("on=" + (on ? 1 : 0) + "&baud=" + baud);
};
$("bridgeAuto").onchange = () => {
  const baud = parseInt($("bridgeBaudSel").value, 10) || 115200;
  bridgeCall("persist=" + ($("bridgeAuto").checked ? 1 : 0) + "&baud=" + baud);
};
$("bridgeBaudSel").onchange = () => {
  if (!(S && S.bridge)) return;   // apply live only while the bridge is running
  bridgeCall("on=1&baud=" + (parseInt($("bridgeBaudSel").value, 10) || 115200));
};

async function runCmd(cmd) {
  $("cmdOut").textContent = "$ " + cmd + "\nجارٍ التنفيذ…";
  try {
    const d = await api("/api/command?cmd=" + encodeURIComponent(cmd), {method: "POST"});
    $("cmdOut").textContent = "$ " + cmd + "\n" + (((d.output || "").trim()) || "(تم بلا مخرجات)");
  } catch (e) {
    $("cmdOut").textContent = "$ " + cmd + "\nفشل: " + e.message;
  }
  refresh();
}
document.querySelectorAll("[data-cmd]").forEach(b => {
  b.onclick = () => runCmd(b.dataset.cmd);
});
$("cmdSend").onclick = () => {
  const c = $("cmdIn").value.trim();
  if (c) runCmd(c);
};
$("cmdIn").addEventListener("keydown", ev => {
  if (ev.key === "Enter") { ev.preventDefault(); $("cmdSend").click(); }
});
$("cmdPulse").onclick = () => {
  const v = Math.max(1, Math.min(3600, parseInt($("cmdPulseSec").value, 10) || 10));
  runCmd("pulse " + v);
};
$("cmdTimer").onclick = () => {
  const v = Math.max(0, Math.min(1440, parseInt($("cmdTimerMin").value, 10) || 0));
  runCmd("timer " + v);
};
$("cmdForget").onclick = async () => {
  if (!confirm("سيتم حذف بيانات Wi-Fi وإعادة التشغيل إلى وضع الإعداد. متابعة؟")) return;
  $("cmdOut").textContent = "جارٍ حذف الشبكة وإعادة التشغيل…";
  try { await api("/api/forget", {method: "POST"}); } catch (e) {}
};
$("cmdRestart").onclick = async () => {
  if (!confirm("إعادة تشغيل الجهاز؟")) return;
  $("cmdOut").textContent = "جارٍ إعادة التشغيل…";
  try { await api("/api/restart", {method: "POST"}); } catch (e) {}
};

$("scanBtn").onclick = async () => {
  $("wifiMsg").textContent = "جارٍ البحث عن الشبكات…";
  try {
    const d = await api("/api/scan");
    const sel = $("ssidSel");
    sel.innerHTML = '<option value="">— اختر شبكة —</option>';
    (d.networks || []).forEach(n => {
      const o = document.createElement("option");
      o.value = n.ssid;
      o.textContent = n.ssid + " (" + n.rssi + " dBm" + (n.enc ? " 🔒" : "") + ")";
      sel.appendChild(o);
    });
    $("wifiMsg").textContent = (d.networks || []).length + " شبكة.";
  } catch (e) {
    $("wifiMsg").textContent = "تعذر البحث: " + e.message;
  }
};
$("ssidSel").onchange = () => { if ($("ssidSel").value) $("ssidIn").value = $("ssidSel").value; };

$("wifiForm").onsubmit = async ev => {
  ev.preventDefault();
  const ssid = $("ssidIn").value.trim();
  if (!ssid) { $("wifiMsg").textContent = "اكتب اسم الشبكة أولاً."; return; }
  $("wifiMsg").textContent = "جارٍ الحفظ…";
  const body = new URLSearchParams({ssid: ssid, pass: $("passIn").value});
  try {
    await api("/api/wifi", {
      method: "POST",
      headers: {"Content-Type": "application/x-www-form-urlencoded"},
      body: body
    });
    $("wifiMsg").textContent = "تم الحفظ. الجهاز يعيد التشغيل وسيحاول الاتصال بالشبكة…";
  } catch (e) {
    $("wifiMsg").textContent = "فشل الحفظ: " + e.message;
  }
};
$("nameForm").onsubmit = async ev => {
  ev.preventDefault();
  const v = $("nameIn").value.trim();
  if (!v) return;
  try {
    await api("/api/name", {
      method: "POST",
      headers: {"Content-Type": "application/x-www-form-urlencoded"},
      body: new URLSearchParams({value: v})
    });
    refresh();
  } catch (e) { alert("فشل الحفظ: " + e.message); }
};
$("forgetBtn").onclick = async () => {
  if (!confirm("سيتم حذف بيانات الشبكة وإعادة التشغيل إلى وضع الإعداد. متابعة؟")) return;
  try { await api("/api/forget", {method: "POST"}); } catch (e) {}
  alert("أعيد التشغيل. اتصل بشبكة " + (S ? S.apSsid : "FireBeetle-Relay") + " ثم افتح 192.168.4.1");
};

refresh();
setInterval(refresh, 2000);
</script>
</body>
</html>
)HTML";

// ------------------------------ Globals ------------------------------------
Preferences prefs;
WebServer   server(80);
DNSServer   dnsServer;

#if ENABLE_TELNET
WiFiServer telnetServer(TELNET_PORT);

struct TelnetSession {
  WiFiClient client;
  uint8_t    stage    = 0;   // 0 = waiting for password, 1 = shell
  uint8_t    attempts = 0;
  uint8_t    ts       = 0;   // telnet protocol parser state
  bool       skipLF   = false;
  uint32_t   lastRx   = 0;
  String     line;
};
TelnetSession telnetSessions[2];
#endif

String   wifiSsid;
String   wifiPass;
String   deviceName = "ريليه الغرفة";

bool     apMode       = false;
bool     relayOn      = false;
bool     hasDeadline  = false;
uint32_t offAt        = 0;
uint16_t autoOffMinutes = 0;

#if ENABLE_UART_BRIDGE
bool     bridgeMode = false;
bool     bridgeAuto = false;   // remembered in NVS: start bridge after boot
uint32_t bridgeBaud = BRIDGE_BAUD;

void bridgeEnter(uint32_t baud, bool persist);
void bridgeExit();
void bridgePump();
#endif

// Captures the text output of a console command, so the web UI can show it.
class StringPrint : public Print {
public:
  String buf;
  size_t write(uint8_t c) override { buf += (char)c; return 1; }
  size_t write(const uint8_t *data, size_t n) override {
    buf.concat((const char *)data, (unsigned int)n);
    return n;
  }
};

void processCommand(String cmd, Print &out);   // shared serial/Telnet/web parser

// --------------------------- Small helpers ---------------------------------
String jsonEscape(const String &in) {
  String out;
  out.reserve(in.length() + 8);
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c == '\n') out += "\\n";
    else if (c == '\r') { /* drop: the web UI only needs \n */ }
    else if (c == '\t') out += "\\t";
    else if ((uint8_t)c < 0x20) { out += ' '; }
    else out += c;
  }
  return out;
}

void sendJson(int code, const String &body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json; charset=utf-8", body);
}

bool requireAuth() {
  if (strlen(WEB_PASS) == 0) return true;
  if (server.authenticate(WEB_USER, WEB_PASS)) return true;
  server.requestAuthentication();
  return false;
}

uint32_t remainingSeconds() {
  if (!relayOn || !hasDeadline) return 0;
  int32_t d = (int32_t)(offAt - millis());
  return d > 0 ? (uint32_t)(d / 1000) : 0;
}

void armDeadline(uint32_t ms) {
  offAt = millis() + ms;
  hasDeadline = true;
}

void setRelay(bool on) {
  relayOn = on;
  digitalWrite(RELAY_PIN, (on == (bool)RELAY_ACTIVE_HIGH) ? HIGH : LOW);
  prefs.putBool("state", on);
  if (!on) hasDeadline = false;
#if ENABLE_UART_BRIDGE
  if (!bridgeMode) Serial.printf("[relay] %s\n", on ? "ON" : "OFF");
#else
  Serial.printf("[relay] %s\n", on ? "ON" : "OFF");
#endif
}

// ------------------------------ Handlers -----------------------------------
void handleRoot() {
  if (!requireAuth()) return;
  server.send(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleState() {
  if (!requireAuth()) return;
  bool sta = (WiFi.status() == WL_CONNECTED);

  String j;
  j.reserve(380);
  j += "{\"on\":";
  j += relayOn ? "true" : "false";
  j += ",\"name\":\"";
  j += jsonEscape(deviceName);
  j += "\",\"mode\":\"";
  j += apMode ? "ap" : "sta";
  j += "\",\"connected\":";
  j += sta ? "true" : "false";
  j += ",\"ssid\":\"";
  j += jsonEscape(sta ? WiFi.SSID() : wifiSsid);
  j += "\",\"ip\":\"";
  j += (sta ? WiFi.localIP() : WiFi.softAPIP()).toString();
  j += "\",\"rssi\":";
  j += String(sta ? (int)WiFi.RSSI() : 0);
  j += ",\"uptime\":";
  j += String((uint32_t)(millis() / 1000));
  j += ",\"autoOffMin\":";
  j += String(autoOffMinutes);
  j += ",\"remaining\":";
  j += String(remainingSeconds());
#if ENABLE_UART_BRIDGE
  j += ",\"bridge\":";
  j += bridgeMode ? "true" : "false";
  j += ",\"bridgeAuto\":";
  j += bridgeAuto ? "true" : "false";
  j += ",\"bridgeBaud\":";
  j += String(bridgeBaud);
#endif
  j += ",\"apSsid\":\"";
  j += AP_SSID;
  j += "\"}";
  sendJson(200, j);
}

void handleRelay() {
  if (!requireAuth()) return;
  String v = server.arg("state");
  v.trim();
  v.toLowerCase();

  bool target;
  if (v == "on" || v == "1" || v == "true" || v == "open") {
    target = true;
  } else if (v == "off" || v == "0" || v == "false" || v == "close") {
    target = false;
  } else if (v == "toggle") {
    target = !relayOn;
  } else {
    sendJson(400, "{\"ok\":false,\"error\":\"use state=on|off|toggle\"}");
    return;
  }

  setRelay(target);
  if (target) {
    if (autoOffMinutes > 0) armDeadline((uint32_t)autoOffMinutes * 60000UL);
    else hasDeadline = false;
  }

  sendJson(200, String("{\"ok\":true,\"on\":") + (relayOn ? "true" : "false") + "}");
}

void handlePulse() {
  if (!requireAuth()) return;
  long sec = server.arg("seconds").toInt();
  if (sec < 1) sec = 10;
  if (sec > 3600) sec = 3600;

  setRelay(true);
  armDeadline((uint32_t)sec * 1000UL);
  sendJson(200, String("{\"ok\":true,\"on\":true,\"seconds\":") + String(sec) + "}");
}

void handleTimer() {
  if (!requireAuth()) return;
  long m = server.arg("minutes").toInt();
  if (m < 0) m = 0;
  if (m > 1440) m = 1440;

  autoOffMinutes = (uint16_t)m;
  prefs.putUShort("autooff", autoOffMinutes);
  if (relayOn) {
    if (autoOffMinutes > 0) armDeadline((uint32_t)autoOffMinutes * 60000UL);
    else hasDeadline = false;
  }
  sendJson(200, String("{\"ok\":true,\"autoOffMin\":") + String(autoOffMinutes) + "}");
}

// /api/bridge?on=1|0&baud=115200&persist=1|0
//   on      : start/stop the USB-TTL bridge right now
//   baud    : router-side baud rate (USB side always stays 115200)
//   persist : remember in NVS so the bridge also starts after every reboot
// Every argument is optional; without arguments it just reports the state.
void handleBridge() {
  if (!requireAuth()) return;
#if !ENABLE_UART_BRIDGE
  sendJson(400, "{\"ok\":false,\"error\":\"bridge disabled in this build\"}");
#else
  String onArg = server.arg("on");
  onArg.trim();
  onArg.toLowerCase();

  String perArg = server.arg("persist");
  perArg.trim();
  perArg.toLowerCase();

  long baud = (long)bridgeBaud;
  String bArg = server.arg("baud");
  bArg.trim();
  if (bArg.length()) {
    long v = bArg.toInt();
    if (v >= 1200 && v <= 921600) baud = v;
  }

  bool haveOn = true;
  bool target = bridgeMode;
  if (onArg == "1" || onArg == "on" || onArg == "true" || onArg == "start") {
    target = true;
  } else if (onArg == "0" || onArg == "off" || onArg == "false" || onArg == "stop") {
    target = false;
  } else if (onArg.length() == 0) {
    haveOn = false;
  } else {
    sendJson(400, "{\"ok\":false,\"error\":\"use on=1|0\"}");
    return;
  }

  bool havePer = true;
  bool persist = bridgeAuto;
  if (perArg == "1" || perArg == "on" || perArg == "true") {
    persist = true;
  } else if (perArg == "0" || perArg == "off" || perArg == "false") {
    persist = false;
  } else if (perArg.length() == 0) {
    havePer = false;
  } else {
    sendJson(400, "{\"ok\":false,\"error\":\"use persist=1|0\"}");
    return;
  }

  bool stoppedNow = false;
  if (haveOn) {
    if (target) bridgeEnter((uint32_t)baud, false);
    else        { bridgeExit(); stoppedNow = true; }
  }

  if (havePer) {
    bridgeAuto = persist;
    prefs.putBool("brg_on", persist);
    if (persist) {
      bridgeBaud = (uint32_t)baud;
      prefs.putUInt("brg_baud", bridgeBaud);
      // "permanent" also means it should be running right now
      if (!bridgeMode && !stoppedNow) bridgeEnter((uint32_t)baud, false);
    }
  }

  String j = "{\"ok\":true,\"bridge\":";
  j += bridgeMode ? "true" : "false";
  j += ",\"auto\":";
  j += bridgeAuto ? "true" : "false";
  j += ",\"baud\":";
  j += String((unsigned long)bridgeBaud);
  j += "}";
  sendJson(200, j);
#endif
}

// /api/command?cmd=status  -> runs the same parser as the serial/Telnet console
// and returns its text output, so the web UI can act as a real console.
void handleCommand() {
  if (!requireAuth()) return;
  String cmd = server.arg("cmd");
  cmd.trim();
  if (cmd.length() == 0 || cmd.length() > 40) {
    sendJson(400, "{\"ok\":false,\"error\":\"empty or too long command\"}");
    return;
  }

  String lc = cmd;
  lc.toLowerCase();
  if (lc == "forget" || lc == "restart") {
    sendJson(400, "{\"ok\":false,\"error\":\"use /api/forget or /api/restart\"}");
    return;
  }

  StringPrint out;
  out.buf.reserve(512);
  processCommand(cmd, out);

  String j = "{\"ok\":true,\"cmd\":\"";
  j += jsonEscape(cmd);
  j += "\",\"output\":\"";
  j += jsonEscape(out.buf);
  j += "\"}";
  sendJson(200, j);
}

void handleRestart() {
  if (!requireAuth()) return;
  sendJson(200, "{\"ok\":true,\"restart\":true}");
  Serial.println("[cfg] restart requested from the web UI");
  server.client().flush();
  delay(300);
  ESP.restart();
}

void handleName() {
  if (!requireAuth()) return;
  String v = server.arg("value");
  v.trim();
  if (v.length() == 0 || v.length() > 64) {
    sendJson(400, "{\"ok\":false,\"error\":\"name must be 1..64 bytes\"}");
    return;
  }
  deviceName = v;
  prefs.putString("name", deviceName);
  sendJson(200, "{\"ok\":true}");
}

void handleScan() {
  if (!requireAuth()) return;
  int n = WiFi.scanNetworks();

  String j = "{\"networks\":[";
  bool first = true;
  for (int i = 0; i < n; i++) {
    if (!first) j += ',';
    first = false;
    j += "{\"ssid\":\"";
    j += jsonEscape(WiFi.SSID(i));
    j += "\",\"rssi\":";
    j += String((int)WiFi.RSSI(i));
    j += ",\"enc\":";
    j += (WiFi.encryptionType(i) != WIFI_AUTH_OPEN) ? "true" : "false";
    j += "}";
  }
  j += "]}";
  WiFi.scanDelete();
  sendJson(200, j);
}

void handleWifiSave() {
  if (!requireAuth()) return;
  String ssid = server.arg("ssid");
  String pass = server.arg("pass");
  ssid.trim();

  if (ssid.length() == 0 || ssid.length() > 32) {
    sendJson(400, "{\"ok\":false,\"error\":\"bad ssid\"}");
    return;
  }
  if (pass.length() > 63) {
    sendJson(400, "{\"ok\":false,\"error\":\"password too long\"}");
    return;
  }

  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  sendJson(200, "{\"ok\":true,\"restart\":true}");
  Serial.printf("[cfg] wifi \"%s\" saved, restarting\n", ssid.c_str());
  server.client().flush();
  delay(300);
  ESP.restart();
}

void handleForget() {
  if (!requireAuth()) return;
  prefs.remove("ssid");
  prefs.remove("pass");
  sendJson(200, "{\"ok\":true,\"restart\":true}");
  Serial.println("[cfg] credentials erased, restarting into setup AP");
  server.client().flush();
  delay(300);
  ESP.restart();
}

void handleNotFound() {
  if (apMode) {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
    return;
  }
  sendJson(404, "{\"ok\":false,\"error\":\"not found\"}");
}

void setupRoutes() {
  server.on("/", handleRoot);
  server.on("/api/state", handleState);
  server.on("/api/relay", handleRelay);       // GET or POST
  server.on("/api/pulse", handlePulse);
  server.on("/api/timer", handleTimer);
  server.on("/api/name", handleName);
  server.on("/api/scan", handleScan);
  server.on("/api/wifi", HTTP_POST, handleWifiSave);
  server.on("/api/forget", HTTP_POST, handleForget);
  server.on("/api/bridge", handleBridge);     // GET or POST
  server.on("/api/command", handleCommand);   // runs a console command, returns output
  server.on("/api/restart", HTTP_POST, handleRestart);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("[web] server started on port 80");
}

// ------------------------------- Wi-Fi -------------------------------------
bool connectWiFi(uint32_t timeoutMs) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOST_NAME);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());

  Serial.printf("[wifi] connecting to \"%s\"", wifiSsid.c_str());
  uint32_t start = millis();
  uint32_t lastDot = start, lastBlink = 0;
  bool led = false;

  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
    delay(100);
    if (millis() - lastDot >= 1000) {
      lastDot = millis();
      Serial.print('.');
    }
#if USE_STATUS_LED
    if (millis() - lastBlink >= 300) {
      lastBlink = millis();
      led = !led;
      digitalWrite(STATUS_LED, led ? HIGH : LOW);
    }
#endif
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
#if USE_STATUS_LED
    digitalWrite(STATUS_LED, LOW);
#endif
    Serial.printf("[wifi] connected: %s  RSSI %d dBm\n",
                  WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
    return true;
  }
  Serial.println("[wifi] connection failed");
  return false;
}

void startAP() {
  apMode = true;
  WiFi.persistent(false);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(AP_SSID, AP_PASS);
  Serial.printf("[wifi] setup AP \"%s\" (%s) -> http://%s\n",
                AP_SSID, ok ? "ok" : "FAILED",
                WiFi.softAPIP().toString().c_str());
  dnsServer.start(53, "*", WiFi.softAPIP());
}

// ---------------------------- USB-UART bridge -------------------------------
#if ENABLE_UART_BRIDGE

// Raw bidirectional passthrough between UART0 (USB/CH340) and UART2 (D2/D3).
// The USB side stays at 115200; the router side can use another baud, so this
// also works as a baud-rate converter (e.g. a 57600 router console).
void bridgeEnter(uint32_t baud, bool persist) {
  if (baud < 1200)   baud = 1200;
  if (baud > 921600) baud = 921600;

  if (bridgeMode) {
    Serial2.updateBaudRate(baud);
  } else {
    Serial2.setRxBufferSize(2048);
    Serial2.begin(baud, SERIAL_8N1, BRIDGE_RX_PIN, BRIDGE_TX_PIN);
  }
  bridgeBaud = baud;
  bridgeMode = true;

  if (persist) {
    bridgeAuto = true;
    prefs.putBool("brg_on", true);
    prefs.putUInt("brg_baud", baud);
  }
}

// Stops the bridge for now. The "start after reboot" flag is a separate thing,
// controlled by "bridge off" / Ctrl+] on the console and by the web checkbox.
void bridgeExit() {
  if (!bridgeMode) return;
  Serial2.end();
  bridgeMode = false;
  Serial.printf("\r\n[bridge] OFF - USB serial console restored (115200)\r\n");
  Serial.flush();
}

// Called from handleSerial() while bridge mode is active. Work is bounded per
// call so the web server, Telnet and relay timers still get CPU time.
void bridgePump() {
  size_t budget = 256;

  // PC -> router
  while (budget > 0 && Serial.available()) {
    budget--;
    int b = Serial.read();
    if (b == BRIDGE_EXIT_CHAR) { bridgeExit(); return; }
    Serial2.write((uint8_t)b);
  }

  // router -> PC, in chunks
  uint8_t buf[128];
  budget = 256;
  while (budget > 0) {
    size_t n = 0;
    while (n < sizeof(buf) && budget > 0 && Serial2.available()) {
      buf[n++] = (uint8_t)Serial2.read();
      budget--;
    }
    if (n == 0) break;
    Serial.write(buf, n);
  }
}

#endif

// ---------------------------- Serial console -------------------------------
void printStatus(Print &out) {
  out.println("----- status -----");
  out.printf("name     : %s\r\n", deviceName.c_str());
  out.printf("relay    : %s\r\n", relayOn ? "ON" : "OFF");
  out.printf("mode     : %s\r\n", apMode ? "setup AP" : "station");
  out.printf("ip       : %s\r\n", apMode ? WiFi.softAPIP().toString().c_str()
                                           : WiFi.localIP().toString().c_str());
  out.printf("ssid     : %s\r\n", (WiFi.status() == WL_CONNECTED) ? WiFi.SSID().c_str()
                                                                 : wifiSsid.c_str());
  out.printf("rssi     : %d dBm\r\n", (WiFi.status() == WL_CONNECTED) ? (int)WiFi.RSSI() : 0);
  out.printf("timer    : %u min\r\n", (unsigned)autoOffMinutes);
  out.printf("remaining: %u s\r\n", remainingSeconds());
  out.printf("uptime   : %u s\r\n", (uint32_t)(millis() / 1000));
#if ENABLE_UART_BRIDGE
  out.printf("bridge   : %s (%u baud, %s)\r\n",
             bridgeMode ? "ON" : "OFF", (unsigned)bridgeBaud,
             bridgeAuto ? "permanent" : "temporary");
#endif
  out.println("------------------");
}

void processCommand(String cmd, Print &out) {
  cmd.trim();
  cmd.toLowerCase();

  if (cmd == "on") {
    setRelay(true);
    if (autoOffMinutes > 0) armDeadline((uint32_t)autoOffMinutes * 60000UL);
    else hasDeadline = false;
    out.println("relay ON");
  } else if (cmd == "off") {
    setRelay(false);
    out.println("relay OFF");
  } else if (cmd == "toggle") {
    setRelay(!relayOn);
    if (relayOn) {
      if (autoOffMinutes > 0) armDeadline((uint32_t)autoOffMinutes * 60000UL);
      else hasDeadline = false;
    }
    out.println(relayOn ? "relay ON" : "relay OFF");
  } else if (cmd == "status") {
    printStatus(out);
  } else if (cmd.startsWith("pulse ")) {
    long sec = cmd.substring(6).toInt();
    if (sec < 1) sec = 10;
    if (sec > 3600) sec = 3600;
    setRelay(true);
    armDeadline((uint32_t)sec * 1000UL);
    out.printf("pulse %ld s started\r\n", sec);
  } else if (cmd.startsWith("timer ")) {
    long m = cmd.substring(6).toInt();
    if (m < 0) m = 0;
    if (m > 1440) m = 1440;
    autoOffMinutes = (uint16_t)m;
    prefs.putUShort("autooff", autoOffMinutes);
    if (relayOn) {
      if (autoOffMinutes > 0) armDeadline((uint32_t)autoOffMinutes * 60000UL);
      else hasDeadline = false;
    }
    out.printf("auto-off = %u min\r\n", (unsigned)autoOffMinutes);
  } else if (cmd == "bridge" || cmd.startsWith("bridge ")) {
#if ENABLE_UART_BRIDGE
    String arg = cmd.substring(6);
    arg.trim();
    if (arg == "off" || arg == "stop" || arg == "0") {
      if (bridgeMode) {
        bridgeExit();
        out.println("bridge OFF");
      } else {
        out.println("bridge already off");
      }
      bridgeAuto = false;
      prefs.putBool("brg_on", false);
      out.println("auto-start disabled (no bridge after reboot)");
    } else {
      long b = BRIDGE_BAUD;
      if (arg.length()) b = arg.toInt();
      if (b < 1200 || b > 921600) {
        out.println("usage: bridge [1200..921600] | bridge off");
      } else {
        bridgeEnter((uint32_t)b, true);
        out.printf("bridge ON: router %ld baud 8N1, USB console stays 115200\r\n", b);
        out.println("wiring: router TX -> D2 (GPIO25), router RX -> D3 (GPIO26), GND -> GND");
        out.println("exit: Ctrl+] on the USB console, or 'bridge off' over Telnet");
      }
    }
#else
    out.println("bridge support is disabled in this build");
#endif
  } else if (cmd == "forget") {
    prefs.remove("ssid");
    prefs.remove("pass");
    out.println("credentials erased, restarting into setup AP");
    out.flush();
    delay(200);
    ESP.restart();
  } else if (cmd == "restart") {
    out.println("restarting...");
    out.flush();
    delay(200);
    ESP.restart();
  } else if (cmd.length()) {
    out.println("commands: on | off | toggle | status | pulse <sec> | timer <min> | bridge [baud] | bridge off | forget | restart");
  }
}

void handleSerial() {
#if ENABLE_UART_BRIDGE
  if (bridgeMode) { bridgePump(); return; }
#endif
  static String line;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (line.length()) processCommand(line, Serial);
      line = "";
    } else if (line.length() < 96) {
      line += c;
    }
  }
}

// ---------------------------- Telnet console --------------------------------
#if ENABLE_TELNET

void telnetClose(TelnetSession &s) {
  s.client.stop();
  s.client = WiFiClient();
  s.stage    = 0;
  s.attempts = 0;
  s.ts       = 0;
  s.skipLF   = false;
  s.line     = "";
}

void telnetPrompt(TelnetSession &s) {
  s.client.print(F("> "));
}

void telnetWelcome(TelnetSession &s) {
  s.stage    = 1;
  s.attempts = 0;
  s.client.print(F("\r\nOK. commands: on | off | toggle | status | pulse <sec> | "
                   "timer <min> | forget | restart | exit\r\n\r\n"));
  printStatus(s.client);
  telnetPrompt(s);
}

// Print an event to every logged-in telnet session (e.g. timer fired).
void telnetBroadcast(const String &msg) {
  for (auto &s : telnetSessions) {
    if (s.client && s.client.connected() && s.stage == 1) {
      s.client.println();
      s.client.println(msg);
      telnetPrompt(s);
    }
  }
}

void telnetBegin() {
  if (strlen(TELNET_PASS) == 0) {
    Serial.println("[telnet] disabled (empty TELNET_PASS)");
    return;
  }
  telnetServer.begin();
  telnetServer.setNoDelay(true);
  Serial.printf("[telnet] console on port %u (LAN/VPN only)\r\n", (unsigned)TELNET_PORT);
}

void telnetAccept() {
  WiFiClient c = telnetServer.available();
  if (!c) return;

  int slot = -1;
  for (int i = 0; i < 2; i++) {
    if (!telnetSessions[i].client || !telnetSessions[i].client.connected()) {
      slot = i;
      break;
    }
  }
  if (slot < 0) {
    c.print(F("busy, try again later\r\n"));
    c.stop();
    return;
  }

  TelnetSession &s = telnetSessions[slot];
  if (s.client) s.client.stop();
  s.client   = c;
  s.stage    = 0;
  s.attempts = 0;
  s.ts       = 0;
  s.skipLF   = false;
  s.line     = "";
  s.lastRx   = millis();

  c.setNoDelay(true);
  // Ask the client to stop local echo (IAC WILL ECHO + IAC WILL SGA); we echo.
  c.write((const uint8_t *)"\xFF\xFB\x01\xFF\xFB\x03", 6);
  c.print(F("\r\nFireBeetle relay telnet console\r\nPassword: "));
}

void telnetService() {
  telnetAccept();

  for (auto &s : telnetSessions) {
    WiFiClient &c = s.client;
    if (!c) continue;
    if (!c.connected()) { telnetClose(s); continue; }

    uint32_t idle = millis() - s.lastRx;
    if ((s.stage == 0 && idle > 30000UL) || (s.stage == 1 && idle > 600000UL)) {
      c.print(F("\r\ntimeout\r\n"));
      telnetClose(s);
      continue;
    }

    while (c.available()) {
      uint8_t b = c.read();
      s.lastRx = millis();

      // Ignore telnet protocol bytes (IAC ...), keep only user input.
      switch (s.ts) {
        case 0:
          if (b == 0xFF) { s.ts = 1; continue; }
          break;
        case 1:                                  // right after IAC
          if (b == 0xFA) { s.ts = 3; continue; } // SB: subnegotiation
          if (b >= 0xFB && b <= 0xFE) { s.ts = 2; continue; } // + option byte
          s.ts = 0; continue;                    // 2-byte command
        case 2:
          s.ts = 0; continue;                    // option byte
        case 3:
          if (b == 0xFF) { s.ts = 4; continue; }
          continue;                              // subnegotiation payload
        case 4:
          s.ts = (b == 0xF0) ? 0 : 3;            // IAC SE ends subnegotiation
          continue;
      }

      char ch = (char)b;
      if (s.skipLF) {
        s.skipLF = false;
        if (ch == '\n') continue;   // CRLF from Windows telnet = one line
      }
      if (ch == '\r') s.skipLF = true;

      if (ch == '\r' || ch == '\n') {
        c.print(F("\r\n"));
        String line = s.line;
        s.line = "";

        if (s.stage == 0) {
          if (line.length() == 0) {
            c.print(F("Password: "));
          } else if (line == TELNET_PASS) {
            telnetWelcome(s);
          } else if (++s.attempts >= 3) {
            c.print(F("too many attempts\r\n"));
            telnetClose(s);
            break;
          } else {
            c.print(F("wrong password\r\nPassword: "));
          }
        } else {
          String cmd = line;
          cmd.trim();
          if (cmd == "exit" || cmd == "quit") {
            c.print(F("bye\r\n"));
            telnetClose(s);
            break;
          }
          processCommand(cmd, c);
          if (c.connected()) telnetPrompt(s);
        }
      } else if (ch == 0x08 || ch == 0x7F) {
        if (s.line.length()) {
          s.line.remove(s.line.length() - 1);
          c.print(F("\b \b"));
        }
      } else if (ch >= 0x20 && ch < 0x7F) {
        if (s.line.length() < 96) {
          s.line += ch;
          c.print(s.stage == 0 ? '*' : ch);
        }
      }
    }
  }
}

#else
void telnetBegin() {}
void telnetService() {}
void telnetBroadcast(const String &) {}
#endif

// ------------------------------- Main --------------------------------------
void checkAutoOff() {
  if (relayOn && hasDeadline && (int32_t)(millis() - offAt) >= 0) {
    hasDeadline = false;
    setRelay(false);
#if ENABLE_UART_BRIDGE
    if (!bridgeMode) Serial.println("[relay] timer finished");
#else
    Serial.println("[relay] timer finished");
#endif
    telnetBroadcast("[timer] finished: relay OFF");
  }
}

void updateStatusLed() {
#if USE_STATUS_LED
  static uint32_t last = 0;
  static bool led = false;
  if (apMode) {
    if (millis() - last >= 400) {
      last = millis();
      led = !led;
      digitalWrite(STATUS_LED, led ? HIGH : LOW);
    }
  } else if (millis() - last >= 1000) {
    last = millis();
    digitalWrite(STATUS_LED, (WiFi.status() == WL_CONNECTED) ? LOW : HIGH);
  }
#endif
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("FireBeetle ESP32 + Gravity 10A Relay (DFR0473)");

  pinMode(RELAY_PIN, OUTPUT);
#if USE_STATUS_LED
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, LOW);
#endif

  prefs.begin("relay", false);
  deviceName     = prefs.getString("name", deviceName);
  autoOffMinutes = prefs.getUShort("autooff", 0);
  relayOn        = prefs.getBool("state", false);
  digitalWrite(RELAY_PIN, (relayOn == (bool)RELAY_ACTIVE_HIGH) ? HIGH : LOW);
  if (relayOn && autoOffMinutes > 0) {
    armDeadline((uint32_t)autoOffMinutes * 60000UL);
  }

  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");

  if (wifiSsid.length() == 0) {
    Serial.println("[wifi] no saved credentials");
    startAP();
  } else if (!connectWiFi(20000)) {
    startAP();
  } else {
    if (MDNS.begin(HOST_NAME)) {
      MDNS.addService("http", "tcp", 80);
#if ENABLE_TELNET
      if (strlen(TELNET_PASS)) MDNS.addService("telnet", "tcp", TELNET_PORT);
#endif
      Serial.printf("[mdns] http://%s.local\r\n", HOST_NAME);
    }
  }

  setupRoutes();
  if (!apMode) telnetBegin();   // console only on the normal network, not the setup AP

  Serial.println();
  Serial.printf("[relay] initial state: %s\r\n", relayOn ? "ON" : "OFF");
  printStatus(Serial);
  Serial.println("Serial commands: on | off | toggle | status | pulse <sec> | timer <min> | bridge [baud] | bridge off | forget | restart");

#if ENABLE_UART_BRIDGE
  // Remember the last bridge state, so the board behaves like a USB-TTL dongle
  // after a reset or a server reboot. "bridge off" clears it again.
  bridgeBaud = prefs.getUInt("brg_baud", BRIDGE_BAUD);
  if (bridgeBaud < 1200 || bridgeBaud > 921600) bridgeBaud = BRIDGE_BAUD;
  bridgeAuto = prefs.getBool("brg_on", false);
  if (bridgeAuto) {
    Serial.printf("[bridge] auto-start: router %u baud, USB 115200 (Ctrl+] to exit)\r\n",
                  (unsigned)bridgeBaud);
    bridgeEnter(bridgeBaud, false);
  }
#endif
}

void loop() {
  server.handleClient();
  if (apMode) dnsServer.processNextRequest();
  handleSerial();
  telnetService();
  checkAutoOff();
  updateStatusLed();
}
