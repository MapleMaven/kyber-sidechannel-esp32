# Kyber Timing-Based Side-Channel Analysis

**Purpose:** A timing attack harness for Kyber post-quantum encryption running on ESP32. This project measures encryption timing when specific message bits are fixed, enabling differential timing analysis and side-channel vulnerability research.

## Overview

This implementation performs **random profiling** timing analysis on Kyber's CPA-PKE encryption. The test harness:
- Forces bit 0 of the plaintext message to a known value (configurable: 0 or 1)
- Collects thousands of encryption timing measurements
- Outputs precise microsecond timing via serial interface
- Allows statistical analysis to detect timing dependencies on secret key bits

**Attack Model:** Timing-based side-channel analysis (non-invasive)  
**Target:** Kyber lattice-based cryptography (NIST PQC finalist)  
**Platform:** ESP32 microcontroller

## Project Structure

```
KYBERRR/
├── test.ino              # Main timing harness (bit 0 configurable)
├── KYBERRR.ino          # Alternative entry point
├── cpapke.c/h           # Kyber CPA-PKE encryption
├── indcpa.c/h           # IND-CPA key generation
├── poly.c/h, polyvec.c/h # Polynomial arithmetic
├── ntt.c/h              # Number-theoretic transform
├── fips202.c/h          # SHAKE/SHA-3
├── randombytes_esp32.c  # ESP32 RNG integration
└── [other Kyber sources]
```

## Hardware Requirements

- **Board:** ESP32 (any variant with sufficient RAM)
- **Connection:** USB cable for serial communication
- **Serial baud:** 115200

## Build & Upload

### Arduino IDE (Recommended)

1. Open `test.ino` in Arduino IDE
2. Install ESP32 board support (if not already installed):
   - Go to `File > Preferences > Additional Board Manager URLs`
   - Add: `https://dl.espressif.com/dl/package_esp32_index.json`
   - Go to `Tools > Board > Boards Manager`, search "ESP32", and install
3. Select your ESP32 board: `Tools > Board > ESP32 Arduino > [Your Board]`
4. Select COM port: `Tools > Port > COM#`
5. Click **Upload** button (➜ arrow icon)
6. Wait for "Done uploading" message

**Note:** Do NOT use the Arduino IDE Serial Monitor for data capture. Use CoolTerm instead (see below).

### arduino-cli (Alternative Command Line Method)

```powershell
# Install ESP32 core (one-time setup)
arduino-cli core install esp32:esp32

# Compile (adjust FQBN for your board)
arduino-cli compile --fqbn esp32:esp32:esp32 test.ino

# Upload (replace COM3 with your port)
arduino-cli upload -p COM3 --fqbn esp32:esp32:esp32 test.ino

# Monitor serial output and save to file
arduino-cli monitor -p COM3 --baud 115200 > timing_bit0_zero.txt
```

**Common ESP32 FQBNs:**
- Generic ESP32: `esp32:esp32:esp32`
- ESP32-S3: `esp32:esp32:esp32s3`
- ESP32-C3: `esp32:esp32:esp32c3`

## Running the Timing Attack

### Configuration

Edit `test.ino` in Arduino IDE to adjust parameters:

**Trace Count & Message Size:**
```c
const int NUM_TRACES = 3000;  // Increase for better statistics (e.g., 5000-10000)
const int MSG_BYTES = 32;     // Message length in bytes
```

**Bit Selection (inside the `for` loop in `CryptoTask()`):**

The code includes both options with clear comments. Simply uncomment the line you want:

```c
// CHOOSE ONE: Uncomment the line you want to use

g_msg[0] = g_msg[0] & 0xFE;  // Option A: Force bit 0 = 0 (default - currently active)
// g_msg[0] = g_msg[0] | 0x01;  // Option B: Force bit 0 = 1 (commented out)
```

**To switch from bit 0 = 0 to bit 0 = 1:**
1. Comment out Option A by adding `//` at the start: `// g_msg[0] = g_msg[0] & 0xFE;`
2. Uncomment Option B by removing `//`: `g_msg[0] = g_msg[0] | 0x01;`
3. Save the file, click Upload in Arduino IDE
4. Capture new timing data with a different filename

### Attack Methodology

The harness implements **differential timing analysis**:

1. **Key Generation:** Creates Kyber keypair once per run
2. **Trace Collection Loop** (repeated `NUM_TRACES` times):
   - Generate random `MSG_BYTES`-byte message
   - **Fix bit 0:** Force to 0 using `g_msg[0] &= 0xFE` OR to 1 using `g_msg[0] |= 0x01`
   - Measure `kyber_cpapke_encrypt_blocks()` execution time
   - Output timing as `T0:####` (microseconds)
3. **Statistical Analysis:** Compare distributions between bit 0 = 0 vs bit 0 = 1 datasets

### Collecting Data

**Serial Output Format:**
```
--- START RANDOM PROFILE ZERO ---
T0:1234
T0:1198
T0:1256
...
--- COMPLETE ---
```

### Capturing Timing Data with CoolTerm

**Step 1: Install CoolTerm**
- Download from [freeware.the-meiers.org](https://freeware.the-meiers.org/)
- Install and launch CoolTerm

**Step 2: Configure Serial Connection**
1. Click **Options** button
2. **Port Tab:**
   - **Port:** Select your ESP32 COM port (e.g., COM3)
   - **Baudrate:** 115200
   - **Data Bits:** 8
   - **Parity:** None
   - **Stop Bits:** 1
3. Click **OK** to save settings

**Step 3: Start Data Capture (First Run - Bit 0 = 0)**
1. Go to menu: **Connection > Capture to Text File > Start...**
2. Save as: `timings_bit0_zero.txt` (choose your preferred location)
3. Click **Connect** button (should turn green)
4. Wait for ESP32 to complete (you'll see "--- COMPLETE ---" in the terminal)
5. Click **Disconnect** button
6. Stop capture: **Connection > Capture to Text File > Stop**

**Step 4: Capture Second Dataset (Bit 0 = 1)**

1. In Arduino IDE, open `test.ino`
2. Find the bit manipulation section in `CryptoTask()` function:
   ```c
   g_msg[0] = g_msg[0] & 0xFE;  // Option A: currently active
   // g_msg[0] = g_msg[0] | 0x01;  // Option B: commented
   ```
3. Switch the comments:
   ```c
   // g_msg[0] = g_msg[0] & 0xFE;  // Option A: now commented
   g_msg[0] = g_msg[0] | 0x01;  // Option B: now active
   ```
4. Click **Upload** in Arduino IDE
5. In CoolTerm: Start new capture with filename `timings_bit0_one.txt`
6. Click **Connect**, wait for completion, then **Disconnect** and stop capture

**Alternative: arduino-cli (PowerShell)**
```powershell
# Capture bit 0 = 0 data
arduino-cli monitor -p COM3 --baud 115200 > timings_bit0_zero.txt

# After modifying code and re-uploading:
arduino-cli monitor -p COM3 --baud 115200 > timings_bit0_one.txt
```

## Data Analysis

### Quick Statistics (Python)

Create `parse_timings.py`:

```python
import re, sys, statistics

if len(sys.argv) < 2:
    print("Usage: python parse_timings.py timing_file.txt")
    sys.exit(1)

timings = []
with open(sys.argv[1], 'r') as f:
    for line in f:
        match = re.search(r'T0:(\d+)', line)
        if match:
            timings.append(int(match.group(1)))

if timings:
    print(f"Traces:  {len(timings)}")
    print(f"Mean:    {statistics.mean(timings):.2f} µs")
    print(f"Median:  {statistics.median(timings):.2f} µs")
    print(f"Std Dev: {statistics.stdev(timings):.2f} µs")
    print(f"Min:     {min(timings)} µs")
    print(f"Max:     {max(timings)} µs")
else:
    print("No timing data found")
```

**Run analysis:**
```powershell
python parse_timings.py timings_bit0_zero.txt
python parse_timings.py timings_bit0_one.txt
```

### Statistical Tests

For rigorous side-channel analysis:
- **Welch's t-test:** Compare means between bit 0 = 0 and bit 0 = 1 distributions
- **Kolmogorov-Smirnov test:** Detect distribution differences
- **Correlation analysis:** Test multiple bits and key material
- **Visualization:** Plot histograms and overlay distributions

## Reducing Noise

To improve signal-to-noise ratio:

1. **Increase traces:** Set `NUM_TRACES = 10000` or higher
2. **Disable WiFi:** Already done via `WiFi.mode(WIFI_OFF)`
3. **Fix CPU frequency:** Add to `setup()`:
   ```c
   setCpuFrequencyMhz(240);  // Lock to 240 MHz
   ```
4. **Disable Bluetooth:** Ensure BT is off in Arduino IDE settings
5. **Isolate measurements:** Use task pinning (already on core 0)
6. **Power supply:** Use stable USB power or external regulator

## Security Research Notes

⚠️ **Ethical Use:** This tool is for authorized security research and educational purposes only. Do not use on systems you don't own or have explicit permission to test.

**Expected Outcomes:**
- Timing differences may reveal information about secret key coefficients
- Random profiling averages out noise from random message bits
- Signal from fixed bit 0 remains, enabling statistical attacks
- Successful attacks can recover partial key information

**Countermeasures to Test:**
- Constant-time implementations
- Masking/blinding of intermediate values
- Shuffling of operations
- Noise injection

## Extending the Analysis

- **Multiple bits:** Modify to test bit 1, 2, 3, etc.
- **Different positions:** Test bits in different message bytes
- **Key recovery:** Implement full attack to extract secret key
- **Other operations:** Analyze decryption, key generation timing
- **Hardware variations:** Test on different ESP32 models
- **Environmental factors:** Temperature, voltage variations

## Troubleshooting

**No serial output:**
- Check COM port selection
- Verify 115200 baud rate
- Press ESP32 reset button

**Out of memory:**
- Reduce `NUM_TRACES`
- Reduce `MSG_BYTES`
- Check available heap: add `Serial.println(ESP.getFreeHeap());`

**Inconsistent timings:**
- Ensure WiFi/Bluetooth are disabled
- Check for background tasks
- Verify stable power supply
- Run longer trace collection

## References

- [CRYSTALS-Kyber Specification](https://pq-crystals.org/kyber/)
- [NIST Post-Quantum Cryptography](https://csrc.nist.gov/projects/post-quantum-cryptography)
- Timing Attack Papers: Search "timing attacks lattice-based cryptography"


