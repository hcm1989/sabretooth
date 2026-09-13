#pragma once

// Dry-run: Wire.begin + scan 0x20–0x27 + optional config read.
// Never writes PCA9535 output/config registers while ENABLE_RELAYS=0.
void i2cScanOnce();
