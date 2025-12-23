/*
 * Teensy 4.1 Serial Passthrough Debug Tool
 * 
 * Routes USB Serial to any of the 8 hardware UARTs (Serial1-Serial8)
 * with runtime port selection and baud rate configuration.
 * 
 * Commands (press '~' to enter command mode):
 *   p1-p8  : Select serial port 1-8
 *   b<rate>: Set baud rate (e.g., b115200, b9600)
 *   s      : Show current status
 *   h      : Show help
 *   x      : Exit command mode
 * 
 * Default: Serial1 at 115200 baud
 */

// Array of hardware serial port pointers for easy indexing
HardwareSerial* serialPorts[] = {
  nullptr,    // Index 0 unused (placeholder)
  &Serial1,
  &Serial2,
  &Serial3,
  &Serial4,
  &Serial5,
  &Serial6,
  &Serial7,
  &Serial8
};

// Current configuration
int currentPort = 1;
long currentBaud = 115200;
bool commandMode = false;
String commandBuffer = "";

// Escape character to enter command mode
const char ESCAPE_CHAR = '~';

void setup() {
  // Initialize USB Serial
  Serial.begin(115200);
  while (!Serial && millis() < 3000); // Wait for USB Serial (with timeout)
  
  // Initialize all hardware serial ports at default baud rate
  for (int i = 1; i <= 8; i++) {
    serialPorts[i]->begin(currentBaud);
  }
  
  printWelcome();
}

void loop() {
  // Handle USB Serial input
  while (Serial.available()) {
    char c = Serial.read();
    
    if (commandMode) {
      handleCommandMode(c);
    } else {
      if (c == ESCAPE_CHAR) {
        enterCommandMode();
      } else {
        // Pass through to selected serial port
        serialPorts[currentPort]->write(c);
      }
    }
  }
  
  // Handle RX from selected serial port -> USB Serial
  while (serialPorts[currentPort]->available()) {
    char c = serialPorts[currentPort]->read();
    Serial.write(c);
  }
}

void enterCommandMode() {
  commandMode = true;
  commandBuffer = "";
  Serial.println();
  Serial.println(F("======== COMMAND MODE ========"));
  Serial.println(F("Commands: p1-p8, b<rate>, s, h, x"));
  Serial.print(F("CMD> "));
}

void exitCommandMode() {
  commandMode = false;
  commandBuffer = "";
  Serial.println(F("====== PASSTHROUGH MODE ======"));
  Serial.print(F("[Serial"));
  Serial.print(currentPort);
  Serial.print(F(" @ "));
  Serial.print(currentBaud);
  Serial.println(F(" baud]"));
}

void handleCommandMode(char c) {
  if (c == '\r' || c == '\n') {
    Serial.println();
    processCommand(commandBuffer);
    commandBuffer = "";
    if (commandMode) {
      Serial.print(F("CMD> "));
    }
  } else if (c == 127 || c == 8) { // Backspace
    if (commandBuffer.length() > 0) {
      commandBuffer.remove(commandBuffer.length() - 1);
      Serial.print(F("\b \b"));
    }
  } else if (c >= 32 && c <= 126) { // Printable characters
    commandBuffer += c;
    Serial.print(c);
  }
}

void processCommand(String cmd) {
  cmd.trim();
  cmd.toLowerCase();
  
  if (cmd.length() == 0) {
    return;
  }
  
  // Port selection: p1 - p8
  if (cmd.startsWith("p") && cmd.length() == 2) {
    int port = cmd.charAt(1) - '0';
    if (port >= 1 && port <= 8) {
      currentPort = port;
      Serial.print(F("Switched to Serial"));
      Serial.println(currentPort);
    } else {
      Serial.println(F("Invalid port. Use p1-p8."));
    }
  }
  // Baud rate: b<rate>
  else if (cmd.startsWith("b")) {
    String baudStr = cmd.substring(1);
    long newBaud = baudStr.toInt();
    if (isValidBaudRate(newBaud)) {
      setBaudRate(newBaud);
      Serial.print(F("Baud rate set to "));
      Serial.println(currentBaud);
    } else {
      Serial.println(F("Invalid baud rate."));
      Serial.println(F("Common rates: 300, 1200, 2400, 4800, 9600, 19200,"));
      Serial.println(F("38400, 57600, 115200, 230400, 460800, 921600"));
    }
  }
  // Status
  else if (cmd == "s") {
    printStatus();
  }
  // Help
  else if (cmd == "h" || cmd == "?") {
    printHelp();
  }
  // Exit command mode
  else if (cmd == "x") {
    exitCommandMode();
  }
  // Set baud for specific port: p1b115200
  else if (cmd.length() > 3 && cmd.charAt(0) == 'p' && cmd.indexOf('b') > 0) {
    int bIndex = cmd.indexOf('b');
    int port = cmd.substring(1, bIndex).toInt();
    long baud = cmd.substring(bIndex + 1).toInt();
    
    if (port >= 1 && port <= 8 && isValidBaudRate(baud)) {
      currentPort = port;
      setBaudRate(baud);
      Serial.print(F("Switched to Serial"));
      Serial.print(currentPort);
      Serial.print(F(" @ "));
      Serial.print(currentBaud);
      Serial.println(F(" baud"));
    } else {
      Serial.println(F("Invalid port or baud rate."));
    }
  }
  // All ports status
  else if (cmd == "all") {
    printAllPortsInfo();
  }
  else {
    Serial.print(F("Unknown command: "));
    Serial.println(cmd);
    Serial.println(F("Type 'h' for help."));
  }
}

void setBaudRate(long baud) {
  currentBaud = baud;
  serialPorts[currentPort]->end();
  serialPorts[currentPort]->begin(currentBaud);
}

bool isValidBaudRate(long baud) {
  // Accept common baud rates and anything reasonable
  long validRates[] = {300, 600, 1200, 2400, 4800, 9600, 14400, 19200, 
                       28800, 38400, 57600, 76800, 115200, 230400, 
                       250000, 460800, 500000, 921600, 1000000, 
                       1500000, 2000000, 3000000};
  
  for (int i = 0; i < sizeof(validRates) / sizeof(validRates[0]); i++) {
    if (baud == validRates[i]) return true;
  }
  
  // Also accept any rate between 300 and 3000000
  return (baud >= 300 && baud <= 3000000);
}

void printWelcome() {
  Serial.println();
  Serial.println(F("╔══════════════════════════════════════════╗"));
  Serial.println(F("║  Teensy 4.1 Serial Passthrough Debugger  ║"));
  Serial.println(F("╚══════════════════════════════════════════╝"));
  Serial.println();
  Serial.println(F("Press '~' to enter command mode"));
  Serial.println();
  printStatus();
  Serial.println();
  Serial.println(F("====== PASSTHROUGH MODE ======"));
}

void printStatus() {
  Serial.println(F("┌─────────────────────────────┐"));
  Serial.println(F("│      Current Status         │"));
  Serial.println(F("├─────────────────────────────┤"));
  Serial.print(F("│  Active Port : Serial"));
  Serial.print(currentPort);
  printPadding(6 - String(currentPort).length());
  Serial.println(F("│"));
  Serial.print(F("│  Baud Rate   : "));
  Serial.print(currentBaud);
  printPadding(13 - String(currentBaud).length());
  Serial.println(F("│"));
  Serial.println(F("└─────────────────────────────┘"));
}

void printPadding(int count) {
  for (int i = 0; i < count; i++) {
    Serial.print(' ');
  }
}

void printHelp() {
  Serial.println(F("┌─────────────────────────────────────────┐"));
  Serial.println(F("│              Commands                   │"));
  Serial.println(F("├─────────────────────────────────────────┤"));
  Serial.println(F("│  p1-p8     : Select serial port 1-8     │"));
  Serial.println(F("│  b<rate>   : Set baud rate              │"));
  Serial.println(F("│             (e.g., b9600, b115200)      │"));
  Serial.println(F("│  p1b9600   : Set port AND baud at once  │"));
  Serial.println(F("│  s         : Show current status        │"));
  Serial.println(F("│  all       : Show all ports info        │"));
  Serial.println(F("│  h or ?    : Show this help             │"));
  Serial.println(F("│  x         : Exit command mode          │"));
  Serial.println(F("├─────────────────────────────────────────┤"));
  Serial.println(F("│  Press '~' in passthrough mode to       │"));
  Serial.println(F("│  enter command mode                     │"));
  Serial.println(F("└─────────────────────────────────────────┘"));
}

void printAllPortsInfo() {
  Serial.println(F("┌────────────────────────────────────────────┐"));
  Serial.println(F("│         Teensy 4.1 Serial Ports            │"));
  Serial.println(F("├──────┬──────────┬──────────┬───────────────┤"));
  Serial.println(F("│ Port │    TX    │    RX    │    Status     │"));
  Serial.println(F("├──────┼──────────┼──────────┼───────────────┤"));
  
  // Pin assignments for Teensy 4.1
  const int txPins[] = {0, 1, 8, 14, 17, 20, 24, 29, 35};
  const int rxPins[] = {0, 0, 7, 15, 16, 21, 25, 28, 34};
  
  for (int i = 1; i <= 8; i++) {
    Serial.print(F("│  "));
    Serial.print(i);
    Serial.print(F("   │   "));
    if (txPins[i] < 10) Serial.print(' ');
    Serial.print(txPins[i]);
    Serial.print(F("     │   "));
    if (rxPins[i] < 10) Serial.print(' ');
    Serial.print(rxPins[i]);
    Serial.print(F("     │"));
    
    if (i == currentPort) {
      Serial.print(F(" *ACTIVE* "));
      Serial.print(currentBaud);
      // Padding based on baud rate length
      int len = String(currentBaud).length();
      if (len <= 4) Serial.print(F("  "));
      else if (len <= 5) Serial.print(F(" "));
    } else {
      Serial.print(F("               "));
    }
    Serial.println(F("│"));
  }
  
  Serial.println(F("└──────┴──────────┴──────────┴───────────────┘"));
}
