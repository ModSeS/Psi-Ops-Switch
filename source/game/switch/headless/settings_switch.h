// Settings the port keeps on the SD card: the overlay edits them, the renderer and the input layer read them.
// The file is sdmc:/switch/psiops/psiops.toml, written back whenever a value changes so a restart keeps it.
#pragma once

namespace cfg {

struct Values {
    float gamma = 1.3f;        // output brightness, 1.0 is the console's own look, above 1 brightens
    bool aura = false;         // the telekinesis glow, the one draw that cost 10 to 31 ms of a frame
    bool gyro = false;         // the right stick follows the console's rotation
    int gyro_sens = 5;         // 1 slow, 10 fast
    float res_floor = 0.65f;   // how far the picture may shrink when the GPU cannot hold the budget
    float gpu_target = 15.0f;  // ms of GPU time a frame aims at
    int aniso = 4;             // texture anisotropy, 1 cheapest
    bool verbose = false;      // write the per-frame performance report and thread dumps to the log
};

Values& Get();
void Load();            // reads the file once; missing keys keep their defaults
void Save();            // writes every key back
void Touch();           // a value changed: the renderer applies it on its next frame
unsigned Generation();  // bumped by Touch, so a reader can tell it has work to do

}  // namespace cfg
