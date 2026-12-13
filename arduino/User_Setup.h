// Configuración de TFT_eSPI (https://github.com/Bodmer/TFT_eSPI, 2.5.43) para Latiddo Pulse: pantalla
// ST7789 240x240 de la GeekMagic SmallTV Pro y de la placa esp32-4mb (los mismos pines).
// Cópiala encima de <carpeta de bibliotecas de Arduino>/TFT_eSPI/User_Setup.h antes de compilar.
// Es la misma con la que se compiló la 3.18.0 publicada. Solo son valores #define.
#define USER_SETUP_INFO "User_Setup"

// Driver
#define ST7789_DRIVER

// Tamaño pantalla
#define TFT_WIDTH  240
#define TFT_HEIGHT 240

// Inversión de colores
#define TFT_INVERSION_ON

// Pines ESP32 SmallTV Pro
#define TFT_MOSI  23
#define TFT_SCLK  18
#define TFT_CS    -1
#define TFT_DC     2
#define TFT_RST    4
#define TFT_BL    25

#define TFT_BACKLIGHT_ON HIGH

// Fuentes
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

// Velocidad SPI
#define SPI_FREQUENCY     27000000
#define SPI_READ_FREQUENCY 20000000