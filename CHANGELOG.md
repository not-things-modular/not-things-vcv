# CHANGELOG

## 2.0.9 (TBD)

* **TimeSeq**
  * Added TimeSeq Output Expander module
  * Allow up to 96 outputs to be addressed in TimeSeq scripts to allow adressing the TimeSeq Output Expander ports
  * Update JSON Schema definition to v1.4.0 for increase of addressable output ports and to allow trigger-based durations
  * Add support for trigger-based durations in TimeSeq segments iso only time-based durations

## 2.0.8 (2026-07-14)

* **TimeSeq**
  * Added `clocks`
  * Add additional absolute `gate-high-duration` option on `gate actions` as an alternative to the relative `gate-high-ratio`.
  * Updated JSON Schema definition to v1.3.0 for new clock functionality JSON syntax and new `gate-high-duration` property
* **Global**: Updated medium-sized dials to custom design with separate light and dark versions (impacts Ramelig, Ratrilig and Solim)

## 2.0.7 (2026-06-22)

* **TimeSeq**
  * Minor fix in detection of circular `if`, `segment` and `value` references
* **Ramelig**
  * First release of the Ramelig module
* **Ratrilig**
  * First release of the Ratrilig module

## 2.0.6 (2026-03-13)

* **TimeSeq**
  * Added `sequences` with accompanying `sequence values`, and `move-sequence`, `add-to-sequence`, `remove-from-sequence` and `clear-sequence` actions
  * Fixed running state persistence on script loading if the sample rate changes as part of the patch load process (e.g. if VCV Rack is set to auto sample rate)

* **Solim**
  * Updated limit displays to show nearest quantized note (up or down) instead of always showing the note above (UI display update only)

## 2.0.5 (2025-06-28)

* **Global**: Setup GitHub Pages for documentation
* **TimeSeq**
  * Added `max`, `min`, `remain`, `trunc`, `frac`, `round`, `sign` and `vtof` operations in `calc`
  * Added quantization to scales through `tunings` that can be used in `quantize` operation in `calc`
  * Added support for variable length `segments` by allowing the usage of `values` in `duration` instead of only fixed numbers
  * Added `no-limit` option for a `value` with a `voltage` to allow disabling of -10 to 10 limiting of the value (e.g. for usage in variable length segments)
  * Allow `$schema` property on the root of the script to allow automatic JSON Schema validation to be performed in JSON editors that support this.
  * Fixed issue in processing glide action where having a 1-sample duration would not set the correct end value
  * Fixed issue that caused set-variable and trigger actions in the global-actions to not be correctly applied
  * Created JSON Schema definition for the TimeSeq JSON Script (v1.1.0) to allow easier validation and editing of scripts outside of TimeSeq

## 2.0.4 (2025-06-12)

* **TimeSeq**: Fixed issue where loading a new script while already running could cause memory corruption.

## 2.0.3 (2025-06-06)

* **Global**: Updates to overall UI design and preview rendering
* **Solim**: Fixed issue where Solim Output Octaver settings remained active on the main Solim module after disconnecting the Output Octaver expander
* **TimeSeq**: Initial version of TimeSeq sequencer module

## 2.0.2 (2025-04-21)

* **Solim**: Fixed bug where a polyphonic input with more then 7 channels would cause Upper Limit to reset to 0v

## 2.0.1 (2025-03-02)

* **P-SD**: Initial version of the P-SD *(Polyphonic Same and Different)* module

## 2.0.0 (2025-02-15)

* **Solim**: Initial version of Solim, together with SL-I *(Solim Input)*, SL-O *(Solim Output)*, Solim Input Octaver, Solim Output Octaver and SL-R *(Solim Random)* expanders
* **Pi-Po**: Initial version of Polyphonic Input and Polyphonic Output modules
