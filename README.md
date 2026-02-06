# DynamicCompressor

<div align="center">
  <img src="dynamic_compressor_screenshot.png" alt="Dynamic Compressor Screenshot"/>
</div>
<br>

**DynamicCompressor** is a professional-grade audio compressor plugin built with JUCE, featuring a clean interface, precise control over dynamics, and optimized for both creative and corrective audio processing.

---

## Features

- **5 Rotary Controls:** Threshold, Ratio, Attack, Release, and Makeup Gain for complete compression control  
- **Built-in Presets:** Five professionally tuned presets (Default, Vocal, Drum, Bass, Master Bus)  
- **Custom Compression Algorithm:** Clean, transparent compression without artifacts  
- **Stereo Processing:** Full stereo support with independent channel processing  
- **VST3 / AU Compatible:** Built using JUCE for cross-platform compatibility  
- **Low CPU Usage:** Efficient processing suitable for large projects  

---

## Controls

| Control      | Range             | Description |
|--------------|-----------------|-------------|
| Threshold    | -60 dB to 0 dB    | Sets the level at which compression begins |
| Ratio        | 1:1 to 20:1       | Controls compression intensity (1:1 = no compression, 20:1 = limiting) |
| Attack       | 0.1 ms to 100 ms  | How quickly compression responds to signals above threshold |
| Release      | 10 ms to 1000 ms  | How quickly compression stops after signal drops below threshold |
| Makeup Gain  | -12 dB to +12 dB  | Compensates for volume loss after compression |

---

## Presets

- **Default:** -24 dB threshold, 2:1 ratio, 10 ms attack, 100 ms release, 0 dB makeup  
- **Vocal:** -20 dB threshold, 3:1 ratio, 15 ms attack, 150 ms release, +3 dB makeup  
- **Drum:** -30 dB threshold, 4:1 ratio, 5 ms attack, 50 ms release, +6 dB makeup  
- **Bass:** -18 dB threshold, 2.5:1 ratio, 20 ms attack, 200 ms release, +4 dB makeup  
- **Master Bus:** -12 dB threshold, 1.5:1 ratio, 30 ms attack, 300 ms release, +2 dB makeup  

---

## Installation

1. Open `DynamicCompressor.jucer` in **Projucer**.  
2. Save and export for your target IDE (Visual Studio, Xcode, etc.).  
3. Build the plugin in your IDE.  
4. Load the resulting VST/AU in your DAW of choice.

---

## Usage

- **Starting Points:** Use presets as starting points, then tweak to taste  
- **Vocals:** Start with Vocal preset, adjust threshold to control dynamic range  
- **Drums:** Use Drum preset, adjust attack for more/less punch  
- **Mix Bus:** Use Master Bus preset, keep compression subtle (1-3 dB gain reduction)  
- **A/B Testing:** Use makeup gain to match compressed/uncompressed volume  

---

## License

This project is licensed under the MIT License — see [LICENSE](LICENSE.txt) for details.

---

## Contributions

Contributions are welcome! Fork the repository and submit pull requests with improvements or new features.
