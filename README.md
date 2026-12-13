# مشروع: التحكم في ريليه عن طريق Wi-Fi

**FireBeetle ESP32 (DFR0478)** + **Gravity: Digital 10A Relay Module (DFR0473)**

مشروع كامل: تتحكم في الريليه من متصفح الهاتف أو الكمبيوتر عبر شبكة الواي فاي،
مع واجهة عربية، مؤقتات، وحفظ للحالة بعد انقطاع الكهرباء. ويمكن أيضًا استخدام
اللوحة **كمحوّل USB-TTL** لقراءة لوج مودم/راوتر أثناء قطع وتشغيل كهربائه
(القسم 2.3).

---

## ⚠️ تحذير أمان — اقرأه أولًا

وحدة الريليه **DFR0473** مصممة لأحمال الجهد المنخفض فقط:

| البند | القيمة |
|---|---|
| أقصى جهد للتحميل | **35VAC / 30VDC** |
| أقصى تيار | 10A |
| أقصى قدرة | 300W |

**لا توصل هذه الوحدة بكهرباء المنزل 110/230 فولت إطلاقًا**، حتى لو كان الريليه
مكتوبًا عليه 10A. استخدمها مع أحمال 12V أو 24V فقط (شريط LED، مضخة صغيرة،
صمام ماء، مروحة، سولينويد...). للتحكم بأحمال 220V تحتاج ريليه/كونتاكتورًا
مصنّفًا لهذا الجهد (250VAC) وتوصيلًا كهربائيًا آمنًا.

نقاط إضافية:

- افصل مصدر الحمل قبل أي توصيل أو تعديل.
- الحمل له مصدر طاقة مستقل؛ لا تغذّي الحمل من أطراف FireBeetle.
- الأحمال الحثية (مضخات/محركات) تحتاج تخميدًا (diode عكسي للحمل DC أو RC snubber) وتقليل التيار.
- اترك مسافة بين أسلاك الحمل وأسلاك الإشارة.

---

## 1. المتطلبات

### 1.1 العتاد (Hardware)

| المكوّن | إلزامي؟ | ملاحظات |
|---|---|---|
| FireBeetle ESP32 (DFR0478) | ✅ | اللوحة الرئيسية، منفذ USB للطاقة والبرمجة (CH340) |
| Gravity Digital 10A Relay (DFR0473) | ✅ | يعمل من 2.8–5.5V وإشارة 3.3V ✅ |
| كابل Gravity 3 أسلاك (مرفق) | ✅ | أسود = GND، أحمر = VCC، أخضر = إشارة |
| 3 أسلاك دوبونت (أو كابل FIT0896) | ✅ | للتوصيل برؤوس FireBeetle (انظر 2.1.1) |
| كابل **USB-data** | ✅ | ليس كابل شحن فقط — لازم للبرمجة والجسر |
| مصدر USB 5V/1A (أو بطارية LiPo 3.7V) | ✅ | يمكن أن يكون منفذ USB في الكمبيوتر/السيرفر |
| حمل منخفض الجهد + مصدره | ✅ للتشغيل الفعلي | ≤ 30VDC / 10A / 300W — مثال: شريط LED 12V |
| 3 أسلاك دوبونت إضافية | اختياري | TX/RX/GND للجسر مع الراوتر — انظر 2.3 |
| MAX3232 أو مقسم جهد 5V→3.3V | شرطي | فقط إذا كان منفذ الراوتر 5V أو RS-232 — انظر 2.3 |
| جهاز كمبيوتر / سيرفر | ✅ | Windows أو Ubuntu أو macOS — انظر 1.3 |

> **الحد الأدنى:** لوحة + ريليه + 4 أسلاك + كابل USB-data + حمل 12V.
> الجسر يحتاج فقط سلكين إضافيين (`TX` و`GND`) من الراوتر.

### 1.2 الحصول على المشروع

```bash
git clone https://github.com/baalwy2009/firebeetle-relay-wifi.git
cd firebeetle-relay-wifi
```

أو من صفحة GitHub: زر **Code → Download ZIP** ثم فك الضغط.
Git ليس شرطًا لاستخدام المشروع، لكنه أفضل لتحديث الملفات لاحقًا.

### 1.3 البرامج المطلوبة لكل بيئة

| البيئة | رفع الفيرموير | التحكم بالريليه | جسر USB-TTL |
|---|---|---|---|
| **Windows 10/11** | Arduino IDE 2.x + حزمة `esp32` + تعريف CH340 | المتصفح، PowerShell (`curl.exe`)، Git Bash، Telnet | PuTTY |
| **Ubuntu server** (بلا واجهة) | `arduino-cli` + حزمة `esp32` + صلاحية `dialout` | `curl` و`tools/relay.sh` وTelnet | `screen` أو `picocom` |
| **Ubuntu desktop** | Arduino IDE **أو** `arduino-cli` | المتصفح / `curl` / `relay.sh` | `screen` |
| **macOS** | Arduino IDE **أو** `arduino-cli` | المتصفح / `curl` | `screen` |

**أوامر التثبيت المختصرة:**

**Windows (مرة واحدة):**
1. نزّل **Arduino IDE 2.x**: <https://www.arduino.cc/en/software>.
2. `File → Preferences → Additional boards manager URLs`:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. `Tools → Board → Boards Manager` → ابحث **esp32** (Espressif Systems) → **Install**.
4. تعريف CH340: Windows 11 يثبّته غالبًا تلقائيًا. إن لم يظهر `COMx`:
   <https://www.wch-ic.com/downloads/CH341SER_ZIP.html>
5. لا حاجة لأي مكتبات إضافية.

**Ubuntu / Debian (سيرفر أو سطح مكتب):**

```bash
sudo apt update
sudo apt install -y curl git screen

# arduino-cli (ملف واحد، بلا sudo)
mkdir -p ~/.local/bin
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh \
  | BINDIR=~/.local/bin sh
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc

# حزمة ESP32
arduino-cli config init
arduino-cli config add board_manager.additional_urls \
  https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32

# صلاحية الوصول لمنفذ USB (مرة واحدة ثم أعد تسجيل الدخول)
sudo usermod -aG dialout "$USER"
```

> تعريف CH340 مدمج في نواة Linux؛ لا تحتاج تثبيت تعريف.
> التفاصيل الكاملة للرفع في **3.2**، وللجسر في **2.3**.

**macOS:**

```bash
brew install arduino-cli
arduino-cli core install esp32:esp32      # بعد إضافة رابط الحزمة كما في 3.3
```

**أدوات اختيارية (Ubuntu):**

```bash
sudo apt install -y avahi-utils jq       # حل relay.local + تنسيق JSON
sudo apt install -y picocom              # بديل screen
```

### 1.4 الشبكة والمتصفح

- شبكة Wi‑Fi **2.4GHz** (ESP32 لا يدعم 5GHz نهائيًا).
- اسم الشبكة (SSID) وكلمة مرورها.
- متصفح حديث (Chrome / Edge / Safari / Firefox) لفتح الواجهة العربية.
- جهاز التحكم على **نفس الشبكة**، أو متصل بشبكة الإعداد `FireBeetle-Relay`.
- مُستحسن: حجز IP ثابت للوحة من صفحة الراوتر (DHCP reservation).
- للجسر: منفذ UART في الراوتر (عادة 115200) ووصول إلى أطرافه.

### 1.5 فحص سريع بعد التثبيت

| الفحص | الأمر | النتيجة المتوقعة |
|---|---|---|
| Git (اختياري) | `git --version` | `git version 2.x` |
| arduino-cli | `arduino-cli version` | `arduino-cli  Version: ...` |
| حزمة ESP32 | `arduino-cli core list` | `esp32:esp32  3.x.x` |
| المنفذ (Linux) | `ls -l /dev/ttyUSB*` | `/dev/ttyUSB0` |
| المنفذ (Windows) | Device Manager → Ports | `USB-SERIAL CH340 (COMx)` |
| صلاحية المنفذ | `groups` (Linux) | تحتوي `dialout` |
| screen | `screen --version` | `Screen version 4.x` |
| الرفع | `arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:firebeetle32 wifi_relay` | `Hash of data verified` / `Done uploading` |
| الواجهة | `curl -u admin:relay1234 http://<IP>/api/state` | JSON يحتوي `"on":` |
| الجسر | `screen /dev/ttyUSB0 115200` | مخرجات ESP32، ثم بيانات الراوتر بعد `bridge` |

### 1.6 إصدارات مختبرة

| العنصر | الإصدار / القيمة |
|---|---|
| حزمة ESP32 Arduino | **3.3.12** (`esp32:esp32:firebeetle32`) |
| حجم الفيرموير | **1,018,448 بايت (77%)** من 1,310,720 |
| استهلاك RAM | **49,872 بايت (15%)** |
| Windows | Windows 11 + Arduino IDE 2.x (رفع ناجح) |
| Ubuntu/Debian | الأوامر مكتوبة لـ Ubuntu 20.04+/Debian 12+ |
| جهة USB | 115200 ثابتة (CH340) |
| جهة الراوتر | 9600 … 921600 (افتراضي 115200) |

---


## 2. التوصيل

### 2.1 جانب التحكم (الإشارة)

```
   وحدة الريليه DFR0473              FireBeetle ESP32
   ┌──────────────────┐              ┌──────────────────┐
   │  -  (أسود)  GND  ├──────────────┤ GND              │
   │  +  (أحمر)  VCC  ├──────────────┤ 3V3              │
   │  D  (أخضر) SIG  ├──────────────┤ D7  (GPIO13)     │
   └──────────────────┘              └──────────────────┘
```

- التغذية من **3V3** كافية: الوحدة تعمل من 2.8V، واستهلاك ملف الريليه
  حوالي 60–80mA فقط (الحد الأقصى للوحة 600mA).
- بديل: طرف **VCC** في FireBeetle يعطي جهد USB (5V) عند التشغيل بالـ USB،
  ويمكن استخدامه أيضًا لأن الوحدة تتحمل حتى 5.5V.
- **D7 = GPIO13**: طرف آمن (ليس من أطراف التحميل/الإقلاع). تجنّب
  D5/D6 (مستخدمة لذاكرة الفلاش) وD8/D9/D10 (أطراف strapping).

#### 2.1.1 الكابل: كيف أوصله بـ FireBeetle؟

الكابل المرفق من DFRobot (Gravity Digital Sensor Cable) طرفاه:

| الطرف | الشكل | المسافة | يدخل في |
|---|---|---|---|
| PH2.0 | موصل ثلاثي أسود/أبيض | 2.0mm | مقبس الريلاي (اتجاه واحد فقط) |
| DuPont | ثلاث بنات في قالب واحد | 2.54mm | رؤوس جهاز (Arduino IO Shield أو FireBeetle) |

الألوان حسب مواصفات DFRobot: **أحمر = +VCC، أسود = −GND، أخضر = الإشارة**.
(اللون الأزرق موجود في كابلات Analog/I2C، ولا مشكلة: المهم هو الطرف الثالث
`D` وليس اللون.)

**هل يدخل كما هو في FireBeetle؟ لا — لأن:**

1. الموصل الثلاثي قطعة واحدة، فتضطر الأطراف الثلاثة لتكون **متجاورة**، بينما
   `GND` و`3V3` و`D7` **ليست متجاورة** على لوحة FireBeetle.
2. إذا كانت لوحتك بمقابس أنثى (الشائع)، فالموصل أنثوي أيضًا → لا يتزاوجان.
3. لا تحاول دفع القالب على 3 أطراف متجاورة عشوائية؛ قد تصل 3V3 بـ GND أو
   بمنفذ يجب أن يبقى منخفضًا عند الإقلاع.

**الحلول:**

1. **3 أسلاك دوبونت كوصلة (بدون شراء، ولا قصّ):**
   - لوحتك **بمقابس أنثى**: استخدم 3 أسلاك **ذكر–ذكر**؛ طرف في مقبس اللوحة
     وطرف في إحدى بنات الكابل.
   - لوحتك **بأطراف ذكرية**: استخدم 3 أسلاك **أنثى–ذكر**؛ الأنثى على طرف
     اللوحة والذكر في بنت الكابل.
   - أدخل كل دبوس في البنت المقابلة للسلك نفسه: **أسود → GND، أحمر → 3V3،
     أخضر → D7**.
2. **كابل محوّل جاهز `FIT0896`**: موصل PH2.0 + 3 أطراف دوبونت **ذكرية**
   (مناسب للوحة ذات مقابس أنثى). توجد منه علبة 10 كابلات.
3. **القص واللحام (آخر حل)**: اقطع طرف DuPont، جرّد 5mm، ولحّم الأطراف على
   3 دبابيس ذكر أو أطراف دوبونت مناسبة.

ترتيب أطراف الريلاي حسب DFRobot: **1 = − (GND)، 2 = + (VCC)، 3 = D (إشارة)**.
اتبع الطباعة على اللوحة (`-` و`+` و`D`)؛ لا تعتمد على الألوان وحدها.

### 2.2 جانب الحمل (الطاقة)

الريليه مفتاح: `COM` هو الطرف المشترك، و`NO` (Normally Open) يكون موصولًا
بـ COM عند تشغيل الريليه فقط، و`NC` (Normally Closed) العكس.

```
مصدر الحمل +  ──────── COM
                        │
                       [ الريليه ]
                        │
NO  ─────────────────── + الحمل
مصدر الحمل −  ─────────── − الحمل
```

- الحمل يبقى مفصولًا عند إيقاف الريليه (استخدام NO).
- إن أردت أن يعمل الحمل افتراضيًا عند انقطاع التحكم، استخدم NC بدلًا من NO.

### 2.3 استخدام اللوحة كمحوّل USB-TTL (لوج المودم/الراوتر)

هذه ميزة إضافية: يمكن للوحة أن تعمل **كمحوّل USB-TTL** من وجهة نظر سيرفر
Ubuntu، فيظهر الراوتر على السيرفر كمنفذ `/dev/ttyUSB0`، بينما تتحكم أنت
بالريليه عبر Wi-Fi/Telnet. ESP32 ليس محوّلًا سلبيًا: الفيرموير ينسخ البايتات
بين UART0 (USB) وUART2 (الأطراف D2/D3).

**لا تستخدم D0/D1:** هما UART0 موصولان داخليًا بشريحة CH340، وتوصيل الراوتر
عليهما مع وجود USB يسبب تعارضًا (درايفران على نفس الخط). استخدم D2/D3.

#### التوصيل

```
   الراوتر/المودم                 FireBeetle ESP32
   ┌──────────────┐               ┌──────────────────┐
   │ TX  (3.3V)   ├───────────────┤ D2  (GPIO25) RX  │
   │ RX           ├───────────────┤ D3  (GPIO26) TX  │  اختياري
   │ GND          ├───────────────┤ GND              │
   └──────────────┘               └──────────────────┘
          VCC  ──────────────×  لا توصله
```

| الراوتر | FireBeetle | ملاحظة |
|---|---|---|
| `TX` | `D2` (GPIO25) | خرج الراوتر → دخل ESP32 |
| `RX` | `D3` (GPIO26) | اختياري، للكتابة إلى الراوتر |
| `GND` | `GND` | إلزامي |
| `VCC` | — | لا توصله |

- **3.3V TTL فقط.** أطراف ESP32 لا تتحمل 5V. إن كان TX الراوتر 5V استخدم
  مقسم جهد (1kΩ/2kΩ) أو level shifter.
- **RS-232 (±12V) يحرق اللوحة** — إن كان الراوتر بمنفذ DB9 استخدم MAX3232.
- **GND مشترك ضروري.**
- **للقراءة فقط (الأفضل):** وصّل `TX` و`GND` فقط. يكفي لرؤية boot log،
  ويمنع دفع 3.3V إلى مودم مُطفأ.
- لا تعكس الاتجاه: TX الراوتر → RX اللوحة.

#### التحكم من المتصفح (الأسهل)

في الواجهة العربية توجد بطاقة **«جسر USB ↔ الراوتر (USB-TTL)»**:

| العنصر | الوظيفة |
|---|---|
| قائمة **سرعة منفذ الراوتر** | 9600 … 921600 (الافتراضي 115200) |
| زر **تشغيل / إيقاف الجسر** | يفعّل أو يوقف الجسر فورًا من الهاتف/المتصفح |
| مربع **ربط دائم** | عند تفعيله يُحفظ الوضع في NVS فيبدأ الجسر تلقائيًا بعد كل إعادة تشغيل |
| الشريحة أسفل البطاقة | تعرض: يعمل/متوقف، البود، و«دائم» أو «مؤقت» |

- «ربط دائم» **مفعّل** = مثل محوّل USB-TTL مثبّت دائمًا.
- «ربط دائم» **مغلق** = الجسر يعمل الآن فقط، وبعد إعادة التشغيل يعود للوحة أوامر ESP32.
- كل التغييرات تُطبَّق لحظيًا، ولا تحتاج لفتح المنفذ التسلسلي أصلًا.
- التحكم بالريليه يظل يعمل من نفس الصفحة أثناء عمل الجسر.

#### أوامر الفيرموير (بديل)

```
bridge            # الراوتر على 115200 (الافتراضي) + ربط دائم
bridge 57600      # راوتر على 57600؛ USB يبقى 115200 + ربط دائم
bridge off        # إيقاف الجسر وإلغاء البدء التلقائي
```

- `bridge` بدون وسيط يفعّل الجسر **و** يجعله دائمًا (يبدأ بعد كل إعادة تشغيل).
- `bridge off` يوقف الجسر ويلغي الربط الدائم معًا.
- `Ctrl+]` يوقف الجسر مؤقتًا فقط؛ إذا كان الربط دائمًا سيعود بعد إعادة التشغيل.
- أثناء الجسر يبقى التحكم بالريليه يعمل عبر الواجهة/Telnet/`relay.sh`.
- `status` يعرض `bridge: ON/OFF (baud, permanent|temporary)`.
- الجسر يحوّل البود: USB ثابت 115200، والراوتر يمكن أن يكون 57600/38400/...

#### على سيرفر Ubuntu

```bash
sudo apt update
sudo apt install -y screen
sudo usermod -aG dialout "$USER"    # ثم أعد تسجيل الدخول
ls -l /dev/ttyUSB*                  # عادة /dev/ttyUSB0
screen /dev/ttyUSB0 115200
```

- افتح الطرفية دائمًا على **115200** (جهة USB).
- للخروج من الجسر: `Ctrl+]`، ثم للخروج من `screen`: `Ctrl+A` ثم `K`.
- إذا لم يظهر المنفذ: `dmesg | tail -20` وتأكد أن الكابل USB-data وليس شحنًا فقط.
- **صلاحية:** `dialout`. إذا ظهر `Permission denied` أعد تسجيل الدخول بعد
  `usermod`.
- **ModemManager/brltty** قد يستوليان على المنفذ على Ubuntu:
  ```bash
  sudo systemctl stop ModemManager
  sudo systemctl disable ModemManager
  ```
  أو قاعدة udev (CH340 = `1a86:7523`):
  ```
  # /etc/udev/rules.d/99-firebeetle.rules
  SUBSYSTEM=="tty", ATTRS{idVendor}=="1a86", ATTRS{idProduct}=="7523", ENV{ID_MM_DEVICE_IGNORE}="1"
  ```
  ```bash
  sudo udevadm control --reload-rules && sudo udevadm trigger
  ```
- إذا كان المنفذ مشغولًا: `sudo lsof /dev/ttyUSB0`.

#### سيناريو قطع/تشغيل المودم

- Terminal 1: `screen /dev/ttyUSB0 115200` (الجسر يعمل).
- Terminal 2:
  ```bash
  RELAY_HOST=192.168.1.50 ./tools/relay.sh off
  sleep 5
  RELAY_HOST=192.168.1.50 ./tools/relay.sh on
  ```
- شاهد boot log في Terminal 1. FireBeetle يبقى متغذيًا من USB، لذلك الجسر
  لا ينقطع عند إطفاء المودم.

#### تحذيرات الكهرباء

- **لا تشغّل 220V على DFR0473.** اقطع **+12V DC** فقط بعد محوّل المودم.
- اقطع خط **+** واترك **GND** موصولًا، حتى يبقى مرجع UART مشتركًا.
- تيار الإقلاع (inrush) لمكثفات المحوّل قد يكون عاليًا؛ لا تكرر القطع بسرعة.
- لا تعرّض أطراف UART لجهد 5V أو RS-232.

---

## 3. التثبيت والرفع حسب البيئة

المشروع **لا يحتاج مكتبات خارجية**: `WiFi`, `WebServer`, `ESPmDNS`, `DNSServer`,
`Preferences` كلها ضمن حزمة ESP32. تحتاج فقط حزمة اللوحة + كابل USB-data.

> اسم المنفذ يختلف: **`COM3`/`COM4`…** على Windows، و**`/dev/ttyUSB0`** على Linux.
> أثناء الرفع لا يعمل جسر الراوتر، لأن اللوحة تدخل وضع bootloader — هذا طبيعي.

### 3.1 Windows 10/11 — Arduino IDE (الأسهل)

1. نزّل **Arduino IDE 2.x** من <https://www.arduino.cc/en/software> وثبّته.
2. `File → Preferences → Additional boards manager URLs` وأضف:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. `Tools → Board → Boards Manager` ابحث عن **esp32** (Espressif Systems) وثبّته.
4. افتح `wifi_relay/wifi_relay.ino`، ثم:
   - `Tools → Board → ESP32 Arduino → FireBeetle-ESP32`
   - `Tools → Port → COMx` (منفذ اللوحة)
   - `Tools → Upload Speed → 921600` (إن فشل الرفع جرّب 460800 ثم 115200)
5. اضغط **Upload** (سهم →).
6. إذا لم يظهر المنفذ: ثبّت تعريف **CH340** من
   <https://www.wch-ic.com/downloads/CH341SER_ZIP.html> (غالبًا Windows 11 يثبّته تلقائيًا).
7. للتأكد: `Tools → Serial Monitor` على **115200**.

**التحكم بعد الرفع من Windows:** من المتصفح `http://relay.local` أو `http://<IP>`.

```powershell
# PowerShell — curl.exe مدمج في Windows 10/11
curl.exe -u admin:relay1234 "http://192.168.1.50/api/state"
curl.exe -u admin:relay1234 "http://192.168.1.50/api/relay?state=on"
curl.exe -u admin:relay1234 "http://192.168.1.50/api/relay?state=off"
```

أو شغّل `tools/relay.sh` من **Git Bash** (يأتي مع Git for Windows):

```bash
cd "/c/Users/<اسمك>/.../firebeetle-relay-wifi"
RELAY_HOST=192.168.1.50 ./tools/relay.sh on
RELAY_HOST=192.168.1.50 ./tools/relay.sh status
```

بديل آخر: فعّل Telnet من `Optional features` ثم `telnet 192.168.1.50`.

### 3.2 Ubuntu / Debian — سيرفر بلا واجهة (arduino-cli)

هذا هو الخيار المناسب عندما تكون اللوحة موصولة **مباشرة بسيرفر Ubuntu** عبر USB.

**أ) تثبيت الأدوات (مرة واحدة):**

```bash
# 1) arduino-cli
mkdir -p ~/.local/bin
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh \
  | BINDIR=~/.local/bin sh
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc
arduino-cli version

# 2) حزمة ESP32
arduino-cli config init
arduino-cli config add board_manager.additional_urls \
  https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32

# 3) صلاحية منفذ USB (مرة واحدة، ثم أعد تسجيل الدخول)
sudo usermod -aG dialout "$USER"
```

**ب) الرفع:**

```bash
ls -l /dev/ttyUSB*            # عادة /dev/ttyUSB0؛ CH340 مدمج في نواة Linux
arduino-cli board list        # يتعرف على المنفذ واللوحة

cd firebeetle-relay-wifi
arduino-cli compile --fqbn esp32:esp32:firebeetle32 wifi_relay
arduino-cli upload  -p /dev/ttyUSB0 --fqbn esp32:esp32:firebeetle32 wifi_relay
```

**ج) المتابعة/التجربة:**

```bash
# مراقبة المنفذ التسلسلي
arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200

# تجربة التوصيل فقط (اختياري)
arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:firebeetle32 relay_test
```

- إن فشل الرفع: أوقف `ModemManager` و`brltty` (انظر 2.3)، وتأكد من كابل
  USB-data وليس كابل شحن فقط.
- إن ظهر `Permission denied`: `dialout` لم يُطبَّق بعد — أعد تسجيل الدخول.
- التحكم بالريليه من نفس السيرفر: انظر القسم 6 (`curl` و`relay.sh`).
- قراءة لوج الراوتر: القسم 2.3 (`screen /dev/ttyUSB0 115200`).

### 3.3 macOS

الأسهل هو Arduino IDE كما في 3.1، واسم المنفذ يبدأ بـ `/dev/cu.usbserial-…`.
أو من الطرفية:

```bash
brew install arduino-cli
arduino-cli core install esp32:esp32
arduino-cli compile --fqbn esp32:esp32:firebeetle32 wifi_relay
arduino-cli upload  -p /dev/cu.usbserial-XXXX \
  --fqbn esp32:esp32:firebeetle32 wifi_relay
```

### 3.4 جدول سريع حسب البيئة

| البيئة | رفع الفيرموير | التحكم بالريليه | جسر USB-TTL |
|---|---|---|---|
| Windows 10/11 | Arduino IDE | متصفح / `curl.exe` / Git Bash / Telnet | ممكن عبر PuTTY على نفس الجهاز |
| Ubuntu server | `arduino-cli` | متصفح / `curl` / `relay.sh` / Telnet | `screen /dev/ttyUSB0 115200` |
| Ubuntu desktop | Arduino IDE أو `arduino-cli` | متصفح / `curl` / `relay.sh` | متصفح + `screen` |
| macOS | Arduino IDE أو `arduino-cli` | متصفح / `curl` | `screen` |

> في كل البيئات: جهة USB دائمًا **115200**، والتحكم بالريليه عبر Wi-Fi لا يتأثر
> بعمل الجسر. بعد أول `bridge` (أو «ربط دائم» من المتصفح) يبدأ الجسر تلقائيًا
> بعد كل إعادة تشغيل — أوقفه بـ `bridge off` قبل الرفع إن أردت رؤية سجلات ESP32.

---

## 4. بنية المشروع

```
firebeetle-relay-wifi/
├─ README.md
├─ relay_test/
│  └─ relay_test.ino      ← تجربة التوصيل فقط (تشغيل/إطفاء كل ثانيتين)
├─ wifi_relay/
│  └─ wifi_relay.ino      ← المشروع الكامل (خادم ويب + API + مؤقتات)
└─ tools/
   └─ relay.sh            ← التحكم من طرفية Linux/Ubuntu (on/off/status/pulse)
```

### الخطوة 1: اختبر التوصيل

ارفع `relay_test/relay_test.ino`، افتح `Serial Monitor` بسرعة **115200**.
يجب أن تسمع صوت "تكّة" كل ثانيتين ويضيء LED الوحدة. إذا لم يحدث شيء،
راجع التوصيل قبل الانتقال للمشروع الكامل.

### الخطوة 2: ارفع المشروع الكامل

ارفع `wifi_relay/wifi_relay.ino` ثم افتح `Serial Monitor`.

**أول تشغيل (لا توجد شبكة محفوظة):**

1. ينشئ الجهاز شبكة Wi-Fi اسمها **FireBeetle-Relay** وكلمة مرورها **relay12345**.
2. اتصل بها من الهاتف، ثم افتح **http://192.168.4.1** (قد تفتح صفحة الإعداد تلقائيًا).
3. اضغط **بحث**، اختر شبكة Wi-Fi المنزلية، اكتب كلمة المرور، ثم
   **حفظ الشبكة وإعادة التشغيل**.
4. بعد إعادة التشغيل يتصل الجهاز بالشبكة، ويظهر عنوان IP في `Serial Monitor`.

**الاستخدام اليومي:**

- افتح `http://relay.local` أو `http://<IP>` من أي جهاز على نفس الشبكة.
- عند طلب المتصفح تسجيل الدخول: **admin / relay1234**
  (غيّرها من أعلى ملف `wifi_relay.ino`).
- زر دائري كبير للتشغيل/الإيقاف + مؤقت إيقاف تلقائي + تشغيل مؤقت لعدد ثوانٍ.
- بطاقة **جسر USB ↔ الراوتر** لتشغيل/إيقاف الجسر وخيار «ربط دائم».
- بطاقة **أوامر الجهاز**: كل أوامر Serial/Telnet كأزرار مع شرح عربي لكل أمر،
  ومربع لإدخال أي أمر يدويًا، ومخرجات الأمر تظهر في الصفحة نفسها.

**بطاقة «أوامر الجهاز» — ماذا يفعل كل أمر؟**

| الأمر | الوظيفة |
|---|---|
| `on` | تشغيل الريليه فورًا |
| `off` | إيقاف الريليه فورًا |
| `toggle` | عكس الحالة (تشغيل ↔ إيقاف) |
| `status` | عرض الحالة الكاملة: الاسم، الوضع، IP، الإشارة، المؤقت، الجسر |
| `pulse <sec>` | تشغيل لعدد ثوانٍ (1–3600) ثم إيقاف تلقائي |
| `timer <min>` | إيقاف تلقائي بعد N دقيقة (0 = إلغاء) |
| `bridge [baud]` | تشغيل جسر USB-TTL + ربط دائم (من بطاقة الجسر) |
| `bridge off` | إيقاف الجسر وإلغاء البدء التلقائي |
| `forget` | حذف بيانات Wi-Fi والعودة لوضع الإعداد (يعيد التشغيل) |
| `restart` | إعادة تشغيل اللوحة مع الحفاظ على الإعدادات |

> تنفيذ الأمر يعمل على نفس المحرّك المستخدم في Serial/Telnet، لذلك النتيجة
> متطابقة تمامًا. `forget` و`restart` لهما أزرار منفصلة لأن الجهاز يعيد
> التشغيل قبل أن تُعاد استجابة الأمر.

> إن لم يتصل الجهاز بالشبكة (كلمة مرور خاطئة/شبكة 5GHz فقط/بعيدة)، يعود
> تلقائيًا لوضع الإعداد بعد 20 ثانية. ESP32 يدعم **2.4GHz فقط**.

---

## 5. الإعدادات في الكود

أعلى ملف `wifi_relay.ino`:

```cpp
#define RELAY_PIN          13          // D7 = GPIO13
#define RELAY_ACTIVE_HIGH  1           // DFR0473: HIGH = ON
static const char *AP_SSID  = "FireBeetle-Relay";
static const char *AP_PASS  = "relay12345";   // 8 أحرف على الأقل
static const char *HOST_NAME = "relay";       // http://relay.local
static const char *WEB_USER = "admin";
static const char *WEB_PASS = "relay1234";    // "" = بدون تسجيل دخول

#define ENABLE_TELNET 1
#define TELNET_PORT   23
static const char *TELNET_PASS = "relay1234"; // "" = تعطيل Telnet

#define ENABLE_UART_BRIDGE 1          // جسر USB-TTL للراوتر
#define BRIDGE_RX_PIN      25         // D2 <- TX الراوتر
#define BRIDGE_TX_PIN      26         // D3 -> RX الراوتر
#define BRIDGE_BAUD        115200     // سرعة منفذ الراوتر الافتراضية
```

- **غيّر `WEB_PASS` و`TELNET_PASS`** قبل الاستخدام الفعلي. كلاهما نص صريح
  عبر HTTP/Telnet غير مشفّر؛ لا تعرّض الجهاز للإنترنت مباشرة، واستخدمه داخل
  شبكتك أو عبر VPN.
- الحالة (تشغيل/إيقاف)، اسم الجهاز، مؤقت الإيقاف، بيانات الشبكة، وحالة الجسر
  (يعمل/دائم + البود) تُحفظ في ذاكرة NVS وتبقى بعد انقطاع الكهرباء.

---

## 6. واجهة REST API

كل المسارات تحت نفس تسجيل الدخول عند تفعيله.

| الطلب | الوظيفة |
|---|---|
| `GET /api/state` | حالة الجهاز كاملة (JSON) |
| `POST /api/relay?state=on\|off\|toggle` | تشغيل / إيقاف / عكس |
| `POST /api/pulse?seconds=10` | تشغيل لمدة N ثانية (1–3600) |
| `POST /api/timer?minutes=30` | إيقاف تلقائي بعد N دقيقة (0 = إلغاء) |
| `POST /api/name` (body: `value=...`) | تغيير اسم الجهاز |
| `GET /api/scan` | قائمة شبكات Wi-Fi |
| `POST /api/wifi` (body: `ssid=...&pass=...`) | حفظ شبكة وإعادة تشغيل |
| `POST /api/forget` | نسيان الشبكة والعودة لوضع الإعداد |
| `GET/POST /api/bridge?on=1\|0&baud=115200&persist=1\|0` | تشغيل/إيقاف جسر USB-TTL؛ `persist=1` = ربط دائم |
| `GET/POST /api/command?cmd=status` | تنفيذ أي أمر من أوامر Serial/Telnet وإرجاع مخرجاته |
| `POST /api/restart` | إعادة تشغيل اللوحة |

كل الوسائط اختيارية: `on` للتحكم الفوري، `persist` للبدء التلقائي بعد كل إعادة
تشغيل، و`baud` لسرعة منفذ الراوتر (جهة USB تبقى 115200 دائمًا).

أمثلة:

```bash
curl.exe -u admin:relay1234 http://relay.local/api/state
curl.exe -u admin:relay1234 -X POST "http://relay.local/api/relay?state=on"
curl.exe -u admin:relay1234 -X POST "http://relay.local/api/pulse?seconds=15"
curl.exe -u admin:relay1234 -X POST "http://relay.local/api/bridge?on=1&baud=115200&persist=1"
curl.exe -u admin:relay1234 -X POST "http://relay.local/api/bridge?persist=0"
curl.exe -u admin:relay1234 -X POST "http://relay.local/api/command?cmd=status"
```

مثال رد `/api/state`:

```json
{
  "on": true,
  "name": "ريليه الغرفة",
  "mode": "sta",
  "connected": true,
  "ssid": "HomeWiFi",
  "ip": "192.168.1.50",
  "rssi": -55,
  "uptime": 1234,
  "autoOffMin": 0,
  "remaining": 0,
  "bridge": false,
  "bridgeAuto": true,
  "bridgeBaud": 115200,
  "apSsid": "FireBeetle-Relay"
}
```

### أوامر المنفذ التسلسلي (115200)

```
on | off | toggle | status | pulse <ثواني> | timer <دقائق> | bridge [baud] | bridge off | forget | restart
```

مفيدة لاختبار الريليه دون شبكة. و`bridge` يحوّل منفذ USB إلى جسر TTL
للراوتر — التفاصيل في القسم 2.3.

> نفس هذه الأوامر متاحة أيضًا **داخل صفحة الويب** في بطاقة «أوامر الجهاز»،
> مع شرح عربي لكل أمر وأزرار تنفيذ ومخرجات مباشرة — دون الحاجة للمنفذ التسلسلي.

### منفذ Telnet (اختياري)

مفعّل تلقائيًا في وضع الاتصال بالشبكة (STA) على المنفذ **23**، بنفس أوامر
المنفذ التسلسلي + أمر `exit` لإغلاق الجلسة. كلمة المرور: `TELNET_PASS`
(افتراضيًا `relay1234`).

من Windows: فعّل عميل Telnet من
`Settings → System → Optional features → Telnet Client`، ثم:

```
telnet relay.local
```

أو عبر PuTTY: `Connection type = Telnet` و`Port = 23` والعنوان `relay.local`
(أو IP الجهاز من الواجهة/المنفذ التسلسلي).

- الجلسة تُقفل تلقائيًا بعد 30 ثانية بدون كلمة مرور، أو 10 دقائق خمول.
- 3 محاولات كلمة مرور خاطئة = قطع الاتصال.
- للتعطيل: `#define ENABLE_TELNET 0` أو اجعل `TELNET_PASS` فارغة.
- **Telnet نص صريح غير مشفّر** — داخل الشبكة المحلية أو VPN فقط، ولا تفتح
  المنفذ 23 على الإنترنت.

### SSH: لماذا غير ممكن؟

ESP32 ليس حاسوبًا ولا يعمل عليه نظام تشغيل، فلا يوجد `sshd` ولا متسع في
520KB RAM لحزمة SSH كاملة (تشفير، تبادل مفاتيح، جلسات). لا توجد مكتبة SSH
عملية ومستقرة لـ ESP32 على Arduino.

إن أردت قناة مشفّرة، استخدم **نفق SSH** من جهاز آخر على نفس الشبكة:

```
ssh -L 2323:relay.local:23 user@your-server
```

ثم على نفس الجهاز:

```
telnet 127.0.0.1 2323
```

فتنتقل جلسة Telnet مشفّرة داخل نفق SSH. البديل الآخر: HTTPS/MQTT-TLS عبر
وسيط، أو واجهة الويب الحالية داخل VPN.

> Telnet هنا للتحكم بالريليه فقط (تشغيل/إطفاء/حالة/مؤقت)، وليس صدفة Linux.

### التحكم من طرفية Ubuntu/Linux

**المتطلبات:** أن يكون سيرفر Ubuntu على **نفس شبكة المودم**، ثم:

```bash
sudo apt update && sudo apt install -y curl avahi-utils jq
```

`avahi-utils` لحل اسم `relay.local`، و`jq` اختياري لتنسيق JSON.

**اعرف عنوان الجهاز:**

```bash
avahi-resolve -n relay.local        # مثال: relay.local  192.168.1.50
```

أو من صفحة الراوتر (DHCP clients) أو من المنفذ التسلسلي عند الإقلاع.
والأفضل: احجز عنوان IP ثابتًا للجهاز في الراوتر.

**أوامر مباشرة (GET + Basic Auth):**

```bash
curl -u admin:relay1234 "http://relay.local/api/relay?state=on"
curl -u admin:relay1234 "http://relay.local/api/relay?state=off"
curl -u admin:relay1234 "http://relay.local/api/relay?state=toggle"
curl -u admin:relay1234 "http://relay.local/api/pulse?seconds=10"
curl -u admin:relay1234 "http://relay.local/api/timer?minutes=30"
curl -u admin:relay1234 "http://relay.local/api/state"
```

- `401` = المستخدم أو كلمة المرور خطأ.
- إن لم يُحلّ `relay.local` استخدم IP الجهاز بدلًا منه.
- البديل بدون curl:
  ```bash
  wget -qO- --user=admin --password=relay1234 \
    "http://relay.local/api/relay?state=on"
  ```

**السكربت الجاهز `tools/relay.sh`:**

```bash
chmod +x tools/relay.sh
RELAY_HOST=192.168.1.50 ./tools/relay.sh on
RELAY_HOST=192.168.1.50 ./tools/relay.sh status
RELAY_HOST=192.168.1.50 ./tools/relay.sh pulse 5
```

اجعله أوامر قصيرة عبر `~/.bashrc`:

```bash
export RELAY_HOST=192.168.1.50
export RELAY_PASS="relay1234"          # غيّرها
alias relay-on="$HOME/tools/relay.sh on"
alias relay-off="$HOME/tools/relay.sh off"
alias relay-status="$HOME/tools/relay.sh status"
```

ثم `source ~/.bashrc` واستخدم: `relay-on` / `relay-off` / `relay-status`.

**جدولة يومية بـ cron:**

```bash
crontab -e
```

```
RELAY_HOST=192.168.1.50
0 6 * * * /home/USER/tools/relay.sh on  >/dev/null 2>&1
0 7 * * * /home/USER/tools/relay.sh off >/dev/null 2>&1
```

> cron لا يقرأ `~/.bashrc`، لذلك ضع `RELAY_HOST` في أعلى crontab
> (أو داخل السكربت نفسه).

**إذا كان سيرفر Ubuntu بعيدًا (VPS/سحابة):**
الجهاز خلف مودم منزلك، فلا يصل إليه السيرفر مباشرة. اختر أحد الحلول:

1. **Tailscale/WireGuard** على جهاز منزلي (راسبيري باي/حاسوب) كبوابة،
   ثم استخدم IP الجهاز من السيرفر.
2. **نفق SSH عكسي** من جهاز منزلي:
   ```
   ssh -N -R 127.0.0.1:8080:relay.local:80 user@vps
   ```
   ثم على VPS:
   ```
   curl -u admin:relay1234 "http://127.0.0.1:8080/api/relay?state=on"
   ```
   استخدم `autossh` أو خدمة systemd ليبقى النفق دائمًا.
3. **لا تفتح المنفذ 80 على الإنترنت** عبر port forwarding: الواجهة HTTP
   وBasic Auth غير مشفّرة. استخدم VPN.

> غيّر `WEB_PASS` قبل الاستخدام، ولا تعرّض الجهاز للإنترنت مباشرة.

---

## 7. الربط مع Home Assistant (اختياري)

```yaml
rest_command:
  relay_on:
    url: "http://relay.local/api/relay?state=on"
    method: POST
    username: admin
    password: relay1234
  relay_off:
    url: "http://relay.local/api/relay?state=off"
    method: POST
    username: admin
    password: relay1234

sensor:
  - platform: rest
    name: "Relay State Raw"
    resource: "http://relay.local/api/state"
    username: admin
    password: relay1234
    value_template: "{{ 'on' if value_json.on else 'off' }}"
    scan_interval: 5

switch:
  - platform: template
    switches:
      room_relay:
        friendly_name: "ريليه الغرفة"
        value_template: "{{ is_state('sensor.relay_state_raw', 'on') }}"
        turn_on:
          - action: rest_command.relay_on
        turn_off:
          - action: rest_command.relay_off
```

> بديل احترافي للربط العميق مع Home Assistant: برمجة اللوحة بـ **ESPHome**
> (لكنه يستبدل هذا الكود بالكامل).

---

## 8. حل المشاكل الشائعة

| المشكلة | الحل |
|---|---|
| لا يظهر منفذ COM | ثبّت تعريف CH340، جرّب كابل USB آخر، اضغط Reset |
| كابل الريلاي لا يدخل في FireBeetle | الموصل الثلاثي قطعة واحدة والأطراف المطلوبة غير متجاورة؛ استخدم 3 أسلاك دوبونت أو كابل FIT0896 — انظر 2.1.1 |
| فشل الرفع | خفّض Upload Speed إلى 460800/115200، أعد توصيل USB |
| الريليه لا ينقر | راجع 3V3 وGND وD7، جرّب `relay_test`، تأكد أن الإشارة HIGH تُشغّل (LED الوحدة يضيء) |
| ينقر لكن الحمل لا يعمل | راجع توصيل COM/NO ومصدر الحمل، وتأكد أن جهد الحمل ≤ 30VDC |
| الجهاز يعيد التشغيل عند تشغيل الريليه | مصدر التغذية ضعيف؛ استخدم USB جيد أو بطارية مشحونة، وأضف مكثف 470µF على 3V3 |
| لا يظهر `relay.local` | استخدم IP من Serial Monitor؛ بعض الشبكات تحجب mDNS |
| الصفحة لا تفتح | تأكد أن الهاتف على نفس الشبكة، وأن الجهاز متصل (نقطة LED/Serial) |
| الشبكة لا تظهر في البحث | الشبكة 5GHz غير مدعومة؛ استخدم 2.4GHz أو hotspot من الهاتف على 2.4GHz |
| نسيت كلمة مرور الواجهة | غيّر `WEB_PASS` في الكود وأعد الرفع |
| فقدت بيانات Wi-Fi | استخدم زر "نسيان الشبكة" أو أرسل `forget` على Serial، أو أعد الرفع مع مسح NVS |
| Telnet لا يتصل | الجهاز يجب أن يكون متصلًا بالشبكة (ليس وضع AP)؛ جرّب IP بدل `relay.local`، وفعّل Telnet Client، واسمح بالمنفذ 23 في جدار الحماية |
| `curl: (22) ... 401` | اسم المستخدم أو كلمة المرور خطأ؛ طابقها مع `WEB_USER`/`WEB_PASS` في الكود |
| `Could not resolve host: relay.local` | ثبّت `avahi-daemon` و`libnss-mdns` (Ubuntu)، أو استخدم IP الجهاز |
| `curl: Connection timed out` | السيرفر على شبكة/VLAN أخرى، أو عزل العملاء (AP isolation) مفعّل في الراوتر، أو الشبكة 5GHz |
| لا يظهر `/dev/ttyUSB0` على Ubuntu | جرّب كابل USB-data، وراجع `dmesg`، وتأكد من تعريف CH340 (مدمج في النواة عادة) |
| `Permission denied` على المنفذ | `sudo usermod -aG dialout $USER` ثم أعد تسجيل الدخول |
| المنفذ مشغول أو يختفي | أوقف `ModemManager` و`brltty`، أو أضف قاعدة udev — انظر 2.3 |
| لوج الراوتر مشوّه | البود غير مطابق، أو TX/RX معكوسان، أو GND غير مشترك، أو مستوى 5V |
| لا تظهر بيانات الراوتر | تأكد أن UART الراوتر مفعّل، والطرفان صحيحان، والجسر `ON` (`status`) |
| يظهر boot log الخاص بـ ESP32 فقط | الجسر غير مفعّل أو TX الراوتر غير موصول |
| الجسر لا يبدأ بعد إعادة التشغيل | فعّل مربع **«ربط دائم»** في الواجهة، أو نفّذ `bridge` مرة؛ وتأكد أن `bridge off` لم يُلغِه |
| زر الجسر في المتصفح لا يعمل | افتح `http://<ip>/` بالكامل (وليس الوضع التسلسلي)، وتأكد من تسجيل الدخول؛ جرّب `curl -u admin:relay1234 -X POST "http://<ip>/api/bridge?on=1"` |

---

## 9. أفكار للتطوير

- **زر فيزيائي** على أحد الأطراف: ضغطة قصيرة = تبديل، ضغطة طويلة = إعادة ضبط Wi-Fi.
- **جدولة زمنية** عبر NTP (مثلًا تشغيل المضخة كل يوم 6 صباحًا).
- **حساس حرارة/رطوبة** (DHT22) وإيقاف الحمل عند تجاوز حد معين.
- **إشعارات تيليجرام** عند تغيّر الحالة.
- **MQTT** للربط مع أنظمة المنازل الذكية بدل HTTP.
- **OTA** لتحديث البرنامج عبر Wi-Fi دون كابل.
- **مفتاح أمان**: لا تسمح بتشغيل الحمل إن كان المستشعر يشير لخطر.

---

## 10. مراجع

- FireBeetle ESP32: <https://wiki.dfrobot.com/dfr0478/>
- Gravity 10A Relay: <https://wiki.dfrobot.com/dfr0473/>
- أمثلة الريليه: <https://wiki.dfrobot.com/dfr0473/docs/19017>
- دليل ESP32 مع Arduino: <https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html>
