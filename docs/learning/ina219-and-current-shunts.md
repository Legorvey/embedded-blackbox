# INA219 & Sensor Arus *Shunt* Berbasis I2C

> **Kaitan dengan Proyek:** `blackbox_power_i2c` (`PLANNED`) akan membaca **INA219** (modul CJMCU-219) melalui **`I2C_NUM_0`** (alamat `0x40`, suplai **`3.3V`**) pada **10 Hz** untuk menyediakan konteks `bus_mv`, `current_ma`, dan `power_mw`.

---

## 1. Prinsip *Current Shunt* & *High-Side Sensing*

Untuk mengukur arus DC tanpa memutus rangkaian terlalu besar, disisipkan resistor presisi bernilai sangat kecil (**shunt resistor**, pada modul CJMCU-219 umumnya $R_{\text{shunt}} = 0.1\ \Omega$, bertanda `R100`):

$$V_{\text{shunt}} = I_{\text{load}} \times R_{\text{shunt}}$$

- **High-Side Sensing:** Shunt dipasang antara sumber `12V+` dan beban (bukan di jalur `GND`). Keunggulannya adalah **ground beban tetap utuh di 0V** (*shared GND* tidak terangkat oleh jatuh tegangan shunt), dan INA219 mampu menahan *common-mode bus voltage* hingga **`26 V`** walaupun suplai logika `Vcc`-nya hanya **`3.3V`**.
- **Disipasi Panas Shunt:** Pada $I = 3.2\text{ A}$ dan $R_{\text{shunt}} = 0.1\ \Omega$:
  $$P_{\text{shunt}} = I^2 R_{\text{shunt}} = 3.2^2 \times 0.1 = 1.024\text{ W}$$
  Pastikan arus uji kontinu jauh di bawah rating daya fisik resistor SMD `R100` pada modul breakout yang digunakan.

---

## 2. Model Register INA219 & Kalibrasi *Integer-Only*

INA219 memiliki 6 register 16-bit utama di bus I2C:
- `0x00` **Configuration:** Mengatur rentang bus (`16V` atau `32V`), *PGA gain* ($\pm 40\text{ mV} \dots \pm 320\text{ mV}$), resolusi ADC (12-bit), dan mode operasi kontinu.
- `0x01` **Shunt Voltage:** Tegangan melintasi shunt (LSB = $10\ \mu\text{V}$, *signed* 2's complement).
- `0x02` **Bus Voltage:** Tegangan pada `VIN-` ke `GND`. Bit `[15:3]` berisi nilai dengan **LSB = `4 mV`**:
  ```c
  uint16_t bus_mv = (uint16_t)((raw_bus_reg >> 3) * 4U);
  ```
- `0x03` **Power** & `0x04` **Current:** Dihitung langsung oleh mesin DSP internal INA219 setelah register `0x05` (**Calibration**) diisi.
- `0x05` **Calibration (`Cal`):** Menghubungkan nilai $R_{\text{shunt}}$ dan resolusi `Current_LSB` yang dipilih menggunakan rumus integer datasheet:
  $$\text{Cal} = \left\lfloor \frac{0.04096}{\text{Current\_LSB} \times R_{\text{shunt}}} \right\rfloor$$
  Misalnya dengan `Current_LSB = 100 uA/bit` ($0.0001\text{ A}$) dan $R_{\text{shunt}} = 0.1\ \Omega$:
  $$\text{Cal} = \frac{0.04096}{0.0001 \times 0.1} = 4096 \text{ (`0x1000`)}$$
  Dengan pemilihan `Current_LSB = 100 uA/bit` dan `Power_LSB = 20 × Current_LSB = 2 mW/bit`, konversi ke `mA` dan `mW` cukup memakai pembagian/perkalian integer murni (`raw_current / 10`, `raw_power * 2`) tanpa `float`.

---

## 3. Mengapa INA219 Dijalankan pada 10 Hz, Bukan 500 Hz?

Transaksi I2C membutuhkan puluhan mikrodetik hingga beberapa milidetik tergantung *clock stretching* dan berbagi bus dengan OLED SSD1306 (`0x3C`). Menjalankan INA219 pada **10 Hz** di **Core 0** menjaga bus I2C tetap longgar sambil tetap menyediakan konteks kondisi tunak (*steady-state*) yang akurat.
