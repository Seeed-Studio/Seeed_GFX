/*
 * GDEB0709E01 - BOE 7.09" six-color ePaper panel (Spectra 6 generation),
 * 1200 x 1600 pixels, dual-COG / dual chip-select (TFT_CS + TFT_CS1),
 * NT61522 + EK73601 chipset. Default Seeed drive board: XIAO ePaper EE02.
 *
 * The register value set below is based on T133A01_Defines.h (13.3" six-color
 * panel of the same family), the value set proven on real 7.09" glass in the
 * Seeed_GFX2 driver (src/driver/epaper/Driver_GDEB0709E01.cpp). On top of that
 * base, four deltas are taken from the vendor GDEB0709E01_ESP32_DualEnv
 * example (Arduino_IDE/GDEB0709E01_Demo/GDEB0709E01.cpp):
 * - PSR second byte 0x69 -> 0x6B (broadcast to both controllers).
 * - POF data byte 0x00 -> 0x01.
 * - POFS(0x03) added after TCON(0x60): master {00 C0 03 A8}, slave
 *   {00 C0 03 9A}. The values differ per controller, so the slave write uses
 *   WRITE_SLAVE_REG() (writecommanddata() only drives the master CS).
 * - CMDA4(0xA4) = {03 00 01 03 00 03 00 00 00} added before PWR, master only.
 *
 * Field notes:
 * - DRF data byte is 0x00, matching the vendor DualEnv example and both
 *   T133A01 drivers. Seeed_GFX2 once shipped 0x01 for this panel, a leftover
 *   from cloning the pre-aa7f758 T133A01 driver (corrected there on
 *   2026-12-15); if a refresh misbehaves, 0x01 is the first byte to flip.
 * - Vendor fallback register values (validated on the vendor's 5V carrier
 *   board only, not on Seeed hardware; documented in Seeed_GFX2
 *   Driver_GDEB0709E01.cpp): 0x74 = {C0 1E 1E CE CE CE 15 15 55},
 *   0x50 (CDI) = F7, 0x06/0x05 (BTST) = {E8 28}, 0xA5 (DCDC) omitted.
 * - A full refresh takes ~27 s at 25 degC and longer when cold. CHECK_BUSY
 *   below polls without a timeout, exactly like T133A01.
 * - 0xE5 (EPD_SET_TEMP) is likely a no-op on this module (on-board I2C
 *   temperature sensor), kept for compatibility with the shared ePaper core.
 *
 * Datasheet facts (Good Display GDEB0709E01 product specification rev1.0,
 * 2026-03-20) relevant to this driver:
 * - BS1 strap selects the host interface: LOW = 4-wire SPI (used here),
 *   HIGH = 3-wire/9-bit. The serial interface is write-only.
 * - The driving waveform lives in the COG OTP ("Provided and downloaded by
 *   BOE") and VCOM is factory-set inside the IC, so no host LUT download and
 *   no VCOM register write are needed.
 * - Operating range 0..50 degC; optical/refresh specs are defined for a
 *   10..40 degC panel surface and refresh time depends on temperature.
 * - Keep a full-white image on the panel for storage and long idle periods
 *   (application-level advice, not enforced by this driver).
 */

#ifndef EPD_WIDTH
#define EPD_WIDTH 1600
#endif

#ifndef EPD_HEIGHT
#define EPD_HEIGHT 1200
#endif

#ifndef TFT_WIDTH
#define TFT_WIDTH EPD_WIDTH
#endif

#ifndef TFT_HEIGHT
#define TFT_HEIGHT EPD_HEIGHT
#endif



#define EPD_COLOR_DEPTH 4

#define USE_COLORFULL_EPAPER

#define MASTER_0         0x00
#define SLAVE_1          0x01
#define MAS_SLA          0x10

#define R00_PSR             0x00
#define R01_PWR             0x01
#define R02_POF             0x02
#define R04_PON             0x04
#define R05_BTST_N          0x05
#define R06_BTST_P          0x06
#define R10_DTM             0x10
#define R12_DRF             0x12
#define R20_LUT0            0x20
#define R30_PLL             0x30
#define R40_TSC             0x40
#define R50_CDI             0x50
#define R61_TRES            0x61
#define R80_AMV             0x80
#define R81_VV              0x81
#define R82_VDCS            0x82
#define R90_PGM             0x90
#define R91_APG             0x91
#define R92_ROTP            0x92
#define RE0_CCSET           0xE0
#define RE3_PWS             0xE3
#define RE5_TSSET           0xE5
#define RA5_DCDC            0xA5

#define TFT_SWRST 0xFF
#define TFT_CASET 0xFF
#define TFT_PASET 0xFF
#define TFT_RAMWR 0xFF
#define TFT_RAMRD 0xFF
#define TFT_INVON R04_PON
#define TFT_INVOFF R02_POF

const unsigned char PSR_V[2] = {
	0xDF, 0x6B
};
const unsigned char PWR_V[6] = {
	0x0F, 0x00, 0x28, 0x2C, 0x28, 0x38
};
const unsigned char POF_V[1] = {
	0x01
};
const unsigned char POFS_M_V[4] = {
	0x00, 0xC0, 0x03, 0xA8
};
const unsigned char POFS_S_V[4] = {
	0x00, 0xC0, 0x03, 0x9A
};
const unsigned char CMDA4_V[9] = {
	0x03, 0x00, 0x01, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00
};
const unsigned char DRF_V[1] = {
	0x00 // DualEnv/T133A01: 0x00; try 0x01 first if refresh misbehaves
};
const unsigned char CDI_V[1] = {
	0x37
};

const unsigned char TRES_V[4] = {
	0x04, 0xB0, 0x03, 0x20
};
const unsigned char AMV_V[2] = {
	0x01, 0x00
};

const unsigned char CCSET_V_CUR[1] = {
	0x01
};

const unsigned char CCSET_V_LOCK[1] = {
	0x03
};

const unsigned char PWS_V[1] = {
	0x22
};

const unsigned char PLL_V[1] = {
	0x08
};

const unsigned char DCDC_V[3] = {
	0x44, 0x54, 0x00
};

const unsigned char BTST_P_V[2] = {
	0xE0, 0x20
};
const unsigned char BTST_N_V[2] = {
	0xE0, 0x20
};
const unsigned char Sleep_V[1] = {
	0xa5
};

const unsigned char r74DataBuf[9]={
    0x00, 0x0C, 0x0C, 0xD9, 0xDD, 0xDD, 0x15, 0x15, 0x55
};
const unsigned char rf0DataBuf[6]={
    0x49, 0x55, 0x13, 0x5D, 0x05, 0x10
};
const unsigned char r60DataBuf[2]={
    0x03, 0x03
};
const unsigned char r86DataBuf[1]={
    0x10
};
const unsigned char rb6DataBuf[1]={
    0x07
};
const unsigned char rb7DataBuf[1]={
    0x01
};
const unsigned char rb0DataBuf[1]={
    0x01
};
const unsigned char rb1DataBuf[1]={
    0x02
};

#define TFT_INIT_DELAY 0

#ifdef TFT_BUSY
#define CHECK_BUSY()               \
    do                             \
    {                              \
        delay(10);                 \
        if (digitalRead(TFT_BUSY)) \
            break;                 \
    } while (true)
#else
#define CHECK_BUSY()
#endif

/* Slave-only register write. writecommanddata() always drives TFT_CS
 * (master), so a slave-only write must use the raw bus, the same way the
 * slave half of EPD_PUSH_NEW_COLORS does. Needed for POFS(0x03), whose
 * master and slave values differ in the vendor DualEnv example. */
#define WRITE_SLAVE_REG(cmd, d, len)                                               \
    do                                                                             \
    {                                                                              \
        digitalWrite(TFT_CS, HIGH);                                                \
        digitalWrite(TFT_CS1, LOW);                                                \
        spi.beginTransaction(SPISettings(SPI_FREQUENCY, MSBFIRST, TFT_SPI_MODE));  \
        DC_C;                                                                      \
        spi.transfer(cmd);                                                         \
        DC_D;                                                                      \
        for (uint16_t _i = 0; _i < (len); _i++)                                    \
            spi.transfer((d)[_i]);                                                 \
        spi.endTransaction();                                                      \
        digitalWrite(TFT_CS1, HIGH);                                               \
    } while (0)


/* Broadcast convention used throughout this file: writecommand() and
 * writecommanddata() only drive TFT_CS (master). Wrapping a call with
 * digitalWrite(TFT_CS1, LOW) ... digitalWrite(TFT_CS1, HIGH) keeps the
 * slave selected for the whole transfer, so BOTH controllers receive it.
 * This is how the vendor example's CSAll(0) broadcasts (PSR, PLL, CDI,
 * TCON, AGID, PWS, TRES, PON/DRF/POF, CCSET, DSLP) are reproduced here.
 * Calls made with TFT_CS1 left HIGH are master-only, matching the vendor
 * WriteMasterRegister() cases (AN_TM 0x74, DCDC, POFS_M, CMDA4, PWR,
 * BTST_P/N, 0xB0/0xB1/0xB6/0xB7). */
#define EPD_UPDATE()        \
    do                      \
    {                       \
        digitalWrite(TFT_CS1, LOW);     \
        writecommand(R04_PON);          \
        CHECK_BUSY();       \
        digitalWrite(TFT_CS1, HIGH);  delay(50);                    \
        digitalWrite(TFT_CS1, LOW);                            \
        writecommanddata(R12_DRF,DRF_V,sizeof(DRF_V));          \
        CHECK_BUSY();       \
        digitalWrite(TFT_CS1, HIGH); delay(30);                    \
        digitalWrite(TFT_CS1, LOW);                            \
        writecommanddata(R02_POF,POF_V,sizeof(POF_V));          \
        CHECK_BUSY();       \
        digitalWrite(TFT_CS1, HIGH); delay(30);                    \
    } while (0)

#define EPD_SLEEP()         \
    do                      \
    {                       \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(0x07,Sleep_V,sizeof(Sleep_V));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        delay(1);                    \
        CHECK_BUSY();                \
    } while (0)

 #define EPD_INIT()                 \
    do                              \
    {                               \
        digitalWrite(TFT_RST, LOW); \
        delay(20);                  \
        digitalWrite(TFT_RST, HIGH);\
        delay(20);                  \
        CHECK_BUSY();                \
        writecommanddata(0x74,r74DataBuf,sizeof(r74DataBuf));          \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(0xF0,rf0DataBuf,sizeof(rf0DataBuf));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(R00_PSR,PSR_V,sizeof(PSR_V));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        writecommanddata(RA5_DCDC,DCDC_V,sizeof(DCDC_V));          \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(R30_PLL,PLL_V,sizeof(PLL_V));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(R50_CDI,CDI_V,sizeof(CDI_V));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(0x60,r60DataBuf,sizeof(r60DataBuf));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        writecommanddata(0x03,POFS_M_V,sizeof(POFS_M_V));          \
        WRITE_SLAVE_REG(0x03,POFS_S_V,sizeof(POFS_S_V));          \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(0x86,r86DataBuf,sizeof(r86DataBuf));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(RE3_PWS,PWS_V,sizeof(PWS_V));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        digitalWrite(TFT_CS1, LOW);                             \
        writecommanddata(R61_TRES,TRES_V,sizeof(TRES_V));          \
        digitalWrite(TFT_CS1, HIGH);                            \
        writecommanddata(0xA4,CMDA4_V,sizeof(CMDA4_V));          \
        writecommanddata(R01_PWR,PWR_V,sizeof(PWR_V));          \
        writecommanddata(0xB6,rb6DataBuf,sizeof(rb6DataBuf));          \
        writecommanddata(R06_BTST_P,BTST_P_V,sizeof(BTST_P_V));          \
        writecommanddata(0xB7,rb7DataBuf,sizeof(rb7DataBuf));          \
        writecommanddata(R05_BTST_N,BTST_N_V,sizeof(BTST_N_V));          \
        writecommanddata(0xB0,rb0DataBuf,sizeof(rb0DataBuf));          \
        writecommanddata(0xB1,rb1DataBuf,sizeof(rb1DataBuf));          \
    } while (0)

#define EPD_WAKEUP()    EPD_INIT()

#define EPD_SET_WINDOW(x1, y1, x2, y2)                  \
    do                                                  \
    {                                                   \
    } while (0)



#define COLOR_GET(color) ( \
    (color) == 0x0F ? 0x00 : \
    (color) == 0x00 ? 0x01 : \
    (color) == 0x02 ? 0x06 : \
    (color) == 0x0B ? 0x02 : \
    (color) == 0x0D ? 0x05 : \
    (color) == 0x06 ? 0x03 : \
    0x01 \
)


#define EPD_PUSH_NEW_COLORS(w, h, colors)   \
    do                                      \
    {                                       \
        digitalWrite(TFT_CS1, LOW);             \
        writecommanddata(RE0_CCSET, CCSET_V_CUR, sizeof(CCSET_V_CUR));  \
        digitalWrite(TFT_CS1, HIGH);     \
        CHECK_BUSY();       \
        delay(10);                    \
        uint16_t bytes_per_blcok_row = (w) / 4;   \
        uint8_t temp1,temp2 ;               \
        digitalWrite(TFT_CS1, HIGH);             \
        digitalWrite(TFT_CS, LOW);             \
        spi.beginTransaction(SPISettings(SPI_FREQUENCY, MSBFIRST, TFT_SPI_MODE));   \
        DC_C; \
        spi.transfer(R10_DTM);                 \
        DC_D; \
        for (uint16_t row = 0; row < (h) ; row++)        \
        {                                   \
            for(uint16_t col = 0; col < bytes_per_blcok_row ; col++)   \
            {                               \
                uint8_t b = (colors[(bytes_per_blcok_row * 2) *row+col]) ;   \
                temp1 =  (b >> 4) & 0x0F;\
                temp2 =   b & 0x0F;\
                spi.transfer(((COLOR_GET(temp1) <<4)|( COLOR_GET(temp2))));\
            }                               \
        }                                   \
        spi.endTransaction();               \
        digitalWrite(TFT_CS, HIGH);             \
        digitalWrite(TFT_CS1, LOW);             \
        spi.beginTransaction(SPISettings(SPI_FREQUENCY, MSBFIRST, TFT_SPI_MODE));   \
        DC_C; \
        spi.transfer(R10_DTM);                 \
        DC_D; \
        for (uint16_t row = 0; row < (h) ; row++)        \
        {                                   \
            for(uint16_t col = 0; col < bytes_per_blcok_row ; col++)   \
            {                               \
                uint8_t b = (colors[(bytes_per_blcok_row * 2) *row+col + bytes_per_blcok_row]) ;   \
                temp1 =  (b >> 4) & 0x0F;\
                temp2 =   b & 0x0F;\
                spi.transfer(((COLOR_GET(temp1) <<4)|( COLOR_GET(temp2))));\
            }                               \
        }                                   \
        spi.endTransaction();               \
        digitalWrite(TFT_CS1, HIGH);             \
    } while (0)

#define EPD_PUSH_NEW_COLORS_FLIP(w, h, colors)                         \
    do                                      \
    {                                       \
        digitalWrite(TFT_CS1, LOW);             \
        writecommanddata(RE0_CCSET, CCSET_V_CUR, sizeof(CCSET_V_CUR));  \
        digitalWrite(TFT_CS1, HIGH);     \
        CHECK_BUSY();       \
        delay(10);                    \
        uint16_t bytes_per_blcok_row = (w) / 4;   \
        uint8_t temp1,temp2 ;               \
        digitalWrite(TFT_CS1, HIGH);             \
        digitalWrite(TFT_CS, LOW);             \
        spi.beginTransaction(SPISettings(SPI_FREQUENCY, MSBFIRST, TFT_SPI_MODE));   \
        DC_C; \
        spi.transfer(R10_DTM);                 \
        DC_D; \
        for (uint16_t row = 0; row < (h) ; row++)        \
        {                                   \
            for(uint16_t col = 0; col < bytes_per_blcok_row ; col++)   \
            {                               \
                uint8_t b = (colors[(bytes_per_blcok_row * 2) * row + (bytes_per_blcok_row - col - 1) + bytes_per_blcok_row]) ;   \
                temp1 =  (b >> 4) & 0x0F;\
                temp2 =   b & 0x0F;\
                spi.transfer(((COLOR_GET(temp1) <<4)|( COLOR_GET(temp2))));\
            }                               \
        }                                   \
        spi.endTransaction();               \
        digitalWrite(TFT_CS, HIGH);             \
        digitalWrite(TFT_CS1, LOW);             \
        spi.beginTransaction(SPISettings(SPI_FREQUENCY, MSBFIRST, TFT_SPI_MODE));   \
        DC_C; \
        spi.transfer(R10_DTM);                 \
        DC_D; \
        for (uint16_t row = 0; row < (h) ; row++)        \
        {                                   \
            for(uint16_t col = 0; col < bytes_per_blcok_row ; col++)   \
            {                               \
                uint8_t b = (colors[(bytes_per_blcok_row * 2) * row + (bytes_per_blcok_row - col - 1)]) ;   \
                temp1 =  (b >> 4) & 0x0F;\
                temp2 =   b & 0x0F;\
                spi.transfer(((COLOR_GET(temp1) <<4)|( COLOR_GET(temp2))));\
            }                               \
        }                                   \
        spi.endTransaction();               \
        digitalWrite(TFT_CS1, HIGH);             \
    } while (0)

#define EPD_PUSH_OLD_COLORS_FILP(w, h, colors)\
    do                                      \
    {                                       \
    } while (0)

#define EPD_PUSH_OLD_COLORS(w, h, colors)   \
    do                                      \
    {                                       \
    } while (0)


#define EPD_SET_TEMP(temp)                  \
    do                                      \
    {                                       \
        uint8_t _temp_val = (uint8_t)(temp); \
        writecommanddata(RE5_TSSET, &_temp_val, 1); \
    } while (0)
