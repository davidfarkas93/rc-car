// ESP32 + Bluepad32 4.1.0 board package (Arduino core 2.x).
// J2: GPIO25=D0, GPIO26=D1, GPIO27=D2, GPIO14=D3, GND.
#include <Arduino.h>
#include <Bluepad32.h>
#include "MotorControl.h"
#include "RemoteInput.h"
#include "WebDebug.h"
#include "BatteryMonitor.h"

// SHIELD P2920 inputs verified on hardware. Motor control is available at boot,
// but outputs stay LOW until neutral + A, then a movement input (LB and RB are the brake).
// Serial 'd' disables motors; 'e' enables them again, requiring a new A press.
constexpr bool kDiagnosticOnly = false;
MotorControl motors;
BatteryMonitor battery;
RemoteInput remote;
WebDebug web;
RemoteFrame debugFrame;
ControllerPtr controller = nullptr;
bool motorReady = false;
bool motorsAllowed = !kDiagnosticOnly;
uint32_t lastLog = 0;
bool receivedGamepadData = false;
uint32_t gamepadReports = 0;
uint32_t otherReports = 0;
uint32_t lastReportMs = 0;
uint32_t lastStatusMs = 0;
uint32_t lastBatteryLogMs = 0;
uint32_t reportGapMs = 0;
uint32_t maxReportGapMs = 0;
uint32_t previousLoopMs = 0;
uint32_t maxLoopGapMs = 0;
constexpr uint32_t kMotorLeaseMs = 250;
StopReason lastStopReason = StopReason::Boot;
void noteStop(StopReason reason) {
  lastStopReason = reason;
  web.addEvent(EventCode::Stop, static_cast<int>(reason));
}

// UART0 is also used by the SDK's console. Keep Arduino's TX interrupt
// buffer disabled: mixing it with direct console writes can race the FIFO.
// Periodic diagnostics must fit in the hardware FIFO (128 bytes).
void printBatteryStatus() {
  const auto reading = battery.reading(millis());
  if (reading.valid)
    Serial.printf("Battery: %.2f V (ADC: %.2f V) NiMH estimate: %u%%\n",
                  reading.voltage, reading.adcVoltage, static_cast<unsigned>(reading.percentage));
  else
    Serial.println("Battery: unavailable (ADC invalid or stale)");
}

void printTimingStatus() {
  Serial.printf("TIMING gap=%lu max_gap=%lu max_loop=%lu ms\n",
                (unsigned long)reportGapMs, (unsigned long)maxReportGapMs,
                (unsigned long)maxLoopGapMs);
}

void printPeerIdentity() {
  if (!controller) {
    Serial.println("PEER: nincs csatlakozott kontroller.");
    return;
  }
  const auto p = controller->getProperties();
  const bool shield = p.vendor_id == 0x0955 && p.product_id == 0x7214;
  Serial.printf("PEER device=%s profile=%s VID=%04x PID=%04x BT=%02X:%02X:%02X:%02X:%02X:%02X\n",
                shield ? "NVIDIA_SHIELD_CONTROLLER" : "OTHER_HID_DEVICE",
                controller->getModelName().c_str(), p.vendor_id, p.product_id,
                p.btaddr[0], p.btaddr[1], p.btaddr[2], p.btaddr[3], p.btaddr[4], p.btaddr[5]);
}

void printConnectionStatus() {
  const bool connected = controller && controller->isConnected();
  Serial.printf("STATUS up_ms=%lu connected=%d gamepad=%d gamepad_reports=%lu other_reports=%lu age_ms=%ld MOTOR=%d\n",
                static_cast<unsigned long>(millis()), connected,
                connected && controller->isGamepad(),
                static_cast<unsigned long>(gamepadReports),
                static_cast<unsigned long>(otherReports),
                gamepadReports || otherReports ? static_cast<long>(uint32_t(millis() - lastReportMs)) : -1L,
                motorsAllowed && motorReady);
}

void onConnectedController(ControllerPtr ctl) {
  // Android fallback may not set the controller class until its first report.
  // Keep the connection here; inspect isGamepad() only when data arrives.
  if (controller != nullptr) {
    ctl->disconnect();
    return;
  }
  motors.stop();
  remote.disconnect();
  debugFrame = RemoteFrame{};
  controller = ctl;
  receivedGamepadData = false;
  gamepadReports = 0;
  otherReports = 0;
  lastReportMs = 0;
  reportGapMs = maxReportGapMs = 0;
  lastStatusMs = millis();
  const auto properties = ctl->getProperties();
  Serial.printf("CONNECTED: %s VID=%04x PID=%04x\n",
                ctl->getModelName().c_str(), properties.vendor_id,
                properties.product_id);
  printPeerIdentity();
  Serial.println("WAITING_FOR_GAMEPAD_DATA: mozditsd meg a kart vagy nyomj gombot.");
  Serial.println("Alaphelyzet + A: engedelyezes; RT/LT: vezetes, LB/RB: fek; B: STOP.");
}

void onDisconnectedController(ControllerPtr ctl) {
  if (controller != ctl) return;
  motors.stop();
  remote.disconnect();
  noteStop(StopReason::Disconnected);
  controller = nullptr;
  debugFrame = RemoteFrame{};
  receivedGamepadData = false;
  Serial.println("DISCONNECTED: STOP. Uj kapcsolat utan ujra A szukseges.");
}

void setup() {
  // Initialize motor pins before starting Bluetooth or printing diagnostics.
  motorReady = motors.begin();
  web.beginRecovery();
  remote.configure(web.loadSettings());
  web.addEvent(EventCode::Boot);
  if (!motorReady) noteStop(StopReason::PwmError);
  Serial.setTxBufferSize(0);
  Serial.begin(115200);
  Serial.printf("\nRC SHIELD P2920 / Bluepad32 / %s\n", kFirmwareVersion);
  Serial.println("d: csak diagnosztika; e: motorproba engedelyezese; s: STOP; p: parositas torlese");
  Serial.println("i: csatlakozott eszkoz Bluetooth-cime es bemeneti allapota");
  Serial.println("RT=elore, LT=hatra, bal kar X=kormany.");
  Serial.printf("Motor engedely=%d. Alaphelyzet + A, majd RT/LT: vezetes; LB/RB: fek.\n",
                motorsAllowed && motorReady);
  if (!motorReady) Serial.println("PWM HIBA: motorok tiltva.");
  battery.begin();
  BP32.setup(&onConnectedController, &onDisconnectedController);
  BP32.enableVirtualDevice(false);
  web.begin();
  // Retain pairing keys across boots. 'p' explicitly clears them.
}

void loop() {
  const uint32_t loopMs = millis();
  if (previousLoopMs && uint32_t(loopMs - previousLoopMs) > maxLoopGapMs)
    maxLoopGapMs = uint32_t(loopMs - previousLoopMs);
  previousLoopMs = loopMs;
  motors.update();
  DriveSettings changedSettings;
  if (web.takeSettings(changedSettings)) {
    motors.stop(); remote.configure(changedSettings);
    noteStop(StopReason::SettingsChanged);
  }
  const bool updated = BP32.update();
  if (!controller || !controller->isConnected()) {
    if (remote.output(millis()).armed) noteStop(StopReason::Disconnected);
    remote.disconnect();
    debugFrame = RemoteFrame{};
    motors.stop();
  } else if (updated && controller->hasData() && controller->isGamepad()) {
    if (gamepadReports) {
      reportGapMs = uint32_t(millis() - lastReportMs);
      if (reportGapMs > maxReportGapMs) maxReportGapMs = reportGapMs;
    }
    ++gamepadReports;
    lastReportMs = millis();
    if (!receivedGamepadData) {
      receivedGamepadData = true;
      Serial.println("GAMEPAD_DATA_OK: erkeznek a gamepad bemenetek.");
    }
    RemoteFrame frame;
    frame.x = controller->axisX();
    frame.forward = controller->throttle();
    frame.reverse = controller->brake();
    frame.arm = controller->a();
    frame.stop = controller->b();
    frame.rb = controller->r1();
    frame.lb = controller->l1();
    frame.cycleMode = controller->x();
    if (frame.stop && !debugFrame.stop) noteStop(StopReason::ButtonB);
    if (frame.x < -512 || frame.x > 512 || frame.forward < 0 || frame.forward > 1023 ||
        frame.reverse < 0 || frame.reverse > 1023) noteStop(StopReason::InvalidInput);
    debugFrame = frame;
    const int oldMode = remote.mode();
    if (!web.controlLocked() && !web.otaPending()) remote.receive(frame, millis());
    if (remote.mode() != oldMode) {
      motors.stop(); noteStop(StopReason::ModeChanged);
      web.addEvent(EventCode::Mode, remote.mode());
    }
    const auto out = remote.output(millis());

    if (uint32_t(millis() - lastLog) >= 200 && Serial.availableForWrite() >= 120) {
      lastLog = millis();
      Serial.printf("X=%d RT=%d LT=%d A=%d B=%d RB=%d LB=%d ARM=%d MOTOR=%d drive=%d steer=%d gap=%lu\n",
                    frame.x, frame.forward, frame.reverse, frame.arm,
                    frame.stop, frame.rb, frame.lb,
                    out.armed, motorsAllowed && motorReady, out.drive, out.steer,
                    (unsigned long)reportGapMs);
    }
  } else if (updated && controller->hasData()) {
    ++otherReports;
    lastReportMs = millis();
    if (remote.output(millis()).armed) noteStop(StopReason::OtherInput);
    // Never interpret keyboard/mouse/unknown report unions as motor inputs.
    remote.disconnect();
    debugFrame = RemoteFrame{};
    motors.stop();
  }
  // Bounded serial handling keeps STOP and connection handling responsive.
  for (int i = 0; i < 8 && Serial.available(); ++i) {
    const char c = Serial.read();
    if (c == 'i') {
      printPeerIdentity();
      printConnectionStatus();
      printTimingStatus();
      printBatteryStatus();
    }
    if (c == 's' || c == 'd' || c == 'e' || c == 'p') {
      motors.stop();
      remote.disconnect();
      noteStop(c == 'd' ? StopReason::Disabled : StopReason::SerialStop);
      if (c == 'd') motorsAllowed = false;
      if (c == 'e' && !web.maintenance()) motorsAllowed = true;
      if (c == 'p') {
        if (controller) controller->disconnect();
        BP32.forgetBluetoothKeys();
      }
      Serial.printf("STOP. Motor engedely=%d. Alaphelyzet + uj A szukseges.\n", motorsAllowed);
    }
  }
  const auto webAction = web.takeAction();
  if (webAction != DebugRequests::None || web.controlLocked() || web.otaPending()) {
    if (web.controlLocked() && !web.maintenance() && remote.output(millis()).armed)
      noteStop(StopReason::SettingsChanged);
    if (webAction == DebugRequests::Stop) noteStop(StopReason::WebStop);
    if (webAction == DebugRequests::Disable) noteStop(web.maintenance() ? StopReason::Maintenance : StopReason::Disabled);
    motors.stop();
    remote.disconnect();
    if (webAction == DebugRequests::Disable || web.maintenance()) motorsAllowed = false;
    else if (webAction == DebugRequests::Enable) motorsAllowed = true;
  }
  // Refresh the motor command from held HID state, including quiet reports.
  // A missing/disconnected link always clears the state before output.
  const auto out = remote.output(millis());
  if (controller && controller->isConnected() && motorReady && motorsAllowed && out.enabled && !web.controlLocked() && !web.otaPending())
    motors.command(out.drive, out.steer, kMotorLeaseMs, out.brake);
  else
    motors.stop();
  // A low-rate heartbeat distinguishes no reports from unrecognized reports.
  if (controller && uint32_t(millis() - lastStatusMs) >= 5000 &&
      Serial.availableForWrite() >= 120) {
    lastStatusMs = millis();
    printConnectionStatus();
    printTimingStatus();
  }
  motors.update();
  web.tickRecovery(motorReady);
  // Battery work follows the existing motor/gamepad/STOP handling. One ADC
  // conversion at most every 50 ms; no sample burst or waiting in this loop.
  battery.update(millis());
  if (uint32_t(millis() - lastBatteryLogMs) >= BatteryConfig::SERIAL_INTERVAL_MS &&
      Serial.availableForWrite() >= 80) {
    lastBatteryLogMs = millis();
    printBatteryStatus();
  }
  DebugSnapshot snapshot;
  snapshot.battery = battery.reading(millis());
  snapshot.settings = remote.settings();
  snapshot.lastStop = lastStopReason;
  snapshot.otaPending = web.otaPending();
  snapshot.canRollback = web.canRollback() && !web.maintenance();
  snapshot.uptime = millis();
  snapshot.connected = controller && controller->isConnected();
  snapshot.gamepad = snapshot.connected && controller->isGamepad();
  snapshot.reports = gamepadReports;
  snapshot.otherReports = otherReports;
  snapshot.hasReport = gamepadReports || otherReports;
  snapshot.age = snapshot.hasReport ? uint32_t(millis() - lastReportMs) : 0;
  snapshot.gap = reportGapMs;
  snapshot.maxGap = maxReportGapMs;
  snapshot.maxLoop = maxLoopGapMs;
  snapshot.motorReady = motorReady;
  snapshot.motorsAllowed = motorsAllowed;
  snapshot.armed = remote.output(millis()).armed;
  snapshot.enabled = snapshot.connected && motorReady && motorsAllowed && !web.controlLocked() && !web.otaPending() && remote.output(millis()).enabled;
  snapshot.x = debugFrame.x; snapshot.rt = debugFrame.forward; snapshot.lt = debugFrame.reverse;
  snapshot.a = debugFrame.arm; snapshot.b = debugFrame.stop; snapshot.rb = debugFrame.rb; snapshot.lb = debugFrame.lb;
  snapshot.requestedDrive = out.drive; snapshot.requestedSteer = out.steer;
  snapshot.requestedBrake = out.brake; snapshot.appliedBrake = motors.appliedBrake();
  snapshot.appliedDrive = motors.appliedDrive(); snapshot.appliedSteer = motors.appliedSteer();
  web.publish(snapshot);
  web.serviceNetwork();
  delay(1);  // Yield to Bluetooth/RTOS; never wait for an input command.
}
