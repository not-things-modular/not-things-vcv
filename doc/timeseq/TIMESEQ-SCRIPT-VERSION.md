# TIMESEQ JSON SCRIPT VERSIONS

*Version history of the JSON script schema for the not-things [TimeSeq](../TIMESEQ.md) module.*

## Table of Contents

* [1.4.0](#version-140)
* [1.3.0](#version-130)
* [1.2.0](#version-120)
* [1.1.0](#version-110)
* [1.0.0](#version-100)

## Version 1.4.0

**Supported from**: TimeSeq TBD, **Release date**: TBD

### Changes

* Changed range of [output port](TIMESEQ-SCRIPT-JSON.md#output) indices from between 1-8 to 1-96 to allow addressing of output ports on the TimeSeq Output Expander.
* Add [trigger-based duration](TIMESEQ-SCRIPT-JSON.md#trigger-based-durations)s

### JSON Schema

Add following property at the root of the JSON Script to allow JSON Schema validation:

```json
{
    "$schema": "https://not-things.com/schemas/timeseq-script-1.4.0.schema.json"
}
```

## Version 1.3.0

**Supported from**: TimeSeq v2.0.8, **Release date**: 2026-07-14

### Changes

* Added [clocks](TIMESEQ-SCRIPT-JSON.md#clock) with [clock lanes](TIMESEQ-SCRIPT-JSON.md#clock-lane)
* Added `gate-high-duration` property on [gate actions](TIMESEQ-SCRIPT-JSON.md#gate-actions) as a constant-length alternative for the existing relative `gate-high-ratio` property.

### JSON Schema

Add following property at the root of the JSON Script to allow JSON Schema validation:

```json
{
    "$schema": "https://not-things.com/schemas/timeseq-script-1.3.0.schema.json"
}
```

## Version 1.2.0

**Supported from**: TimeSeq v2.0.6, **Release date**: 2026-03-13

### Changes

* Added [sequences](TIMESEQ-SCRIPT-JSON.md#sequence)
* Added [sequence](TIMESEQ-SCRIPT-JSON.md#sequence-value) `values` to allow usage of `sequences`.
* Added [move-sequence](TIMESEQ-SCRIPT-JSON.md#move-sequence), [add-to-sequence](TIMESEQ-SCRIPT-JSON.md#add-to-sequence), [remove-from-sequence](TIMESEQ-SCRIPT-JSON.md#remove-from-sequence) and `clear-sequence` actions to manipulate `sequences`.
* Instead of limiting the `and` and `or` [logical if operators](TIMESEQ-SCRIPT-JSON.md#logical-operators) to exactly two child conditionals, allow any number of child conditionals as long as there are at least two.

### JSON Schema

Add following property at the root of the JSON Script to allow JSON Schema validation:

```json
{
    "$schema": "https://not-things.com/schemas/timeseq-script-1.2.0.schema.json"
}
```

## Version 1.1.0

**Supported from**: TimeSeq v2.0.5, **Release date**: 2025-06-28

### Changes

* Added additional [calc](TIMESEQ-SCRIPT-JSON.md#calc) operations: `max`, `min`, `remain`, `trunc`, `frac`, `round`, `quantize`, `sign` and `vtof`
* Introduced a new [tuning](TIMESEQ-SCRIPT-JSON.md#tuning)s element under the [component-pool](TIMESEQ-SCRIPT-JSON.md#component-pool). Allows [value](TIMESEQ-SCRIPT-JSON.md#value)s to be quantized to a scale/tuning using a `quantize` [calc](TIMESEQ-SCRIPT-JSON.md#calc)
* Added new `no-limit` property on `voltage` [value](TIMESEQ-SCRIPT-JSON.md#value)s. Allows disabling of the `-10` to `10` volt limit check on `voltage` values.
* Enabled `samples`, `millis`, `beats` and `hz` properties of [duration](TIMESEQ-SCRIPT-JSON.md#duration)s to be set using a [value](TIMESEQ-SCRIPT-JSON.md#value) (instead of only through fixed numbers), allowing for variable *segment* durations

### JSON Schema

Add following property at the root of the JSON Script to allow JSON Schema validation:

```json
{
    "$schema": "https://not-things.com/schemas/timeseq-script-1.1.0.schema.json"
}
```

## Version 1.0.0

**Supported from**: TimeSeq v2.0.2, **Release date**: 2025-06-06

### Changes

* Initial version of the TimeSeq script
