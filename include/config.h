#pragma once
// ---------------------------------------------------------------------------
// Hardware pins. These are the ORIGINAL Cardputer's values and have NOT been
// verified on the Cardputer ADV. Check them against the ADV schematic before
// relying on SD or IR.
// ---------------------------------------------------------------------------
#define FW_NAME     "Decoy"
#define FW_VERSION  "0.4.0"

// microSD (SPI)
#define SD_SCK_PIN   40
#define SD_MISO_PIN  39
#define SD_MOSI_PIN  14
#define SD_CS_PIN    12

// IR transmitter LED
#define IR_TX_PIN    44
// Optional IR receiver (e.g. a TSOP38238 on the Grove port). -1 = none.
#define IR_RX_PIN    1

// Display rotation. -1 keeps the board default from M5GFX, which is already
// landscape on the Cardputer and Cardputer ADV (the panel driver applies its
// own rotation offset, so forcing 1 here turns the picture sideways).
// Set 0-3 only to override; the firmware always ends up in landscape.
#define DISPLAY_ROTATION -1
