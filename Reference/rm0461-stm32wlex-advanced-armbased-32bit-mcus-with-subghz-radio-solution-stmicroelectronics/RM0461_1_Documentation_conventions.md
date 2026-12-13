# 1 Documentation conventions

## 1.1 General information

The STM32WLEx devices embed an Arm® Cortex®-M4 with DSP.![Arm_logo_black_no_frame](RM0461_12.svg)

**Note:**

Arm and Cortex are registered trademarks of Arm Limited (or its subsidiaries or affiliates) in the US and/or elsewhere.

**Note:**

The Arm word and logo are trademarks of Arm Limited (or its subsidiaries) in the US and/or elsewhere. All rights reserved.

## 1.2 List of abbreviations for registers

The following abbreviations[^a] are used in register descriptions:

 


<div align="left"><table class="_Invisible"><col width="177.09px"/><col width="437.08px"/><tr height="20.79px"><td><p class="Body">read/write (rw)</p></td><td><p class="Body">Software can read and write to this bit.</p></td></tr><tr height="20.79px"><td><p class="Body">read-only (r)</p></td><td><p class="Body">Software can only read this bit. </p></td></tr><tr height="20.79px"><td><p class="Body">write-only (w)</p></td><td><p class="Body">Software can only write to this bit. Reading this bit returns the reset value.</p></td></tr><tr height="40.00px"><td><p class="Body">read/clear write0 (rc_w0)</p></td><td><p class="Body">Software can read as well as clear this bit by writing 0. Writing 1 has no effect on the bit value.</p></td></tr><tr height="40.00px"><td><p class="Body">read/clear write1 (rc_w1)</p></td><td><p class="Body">Software can read as well as clear this bit by writing 1. Writing 0 has no effect on the bit value.</p></td></tr><tr height="40.00px"><td><p class="Body">read/clear write (rc_w)</p></td><td><p class="Body">Software can read as well as clear this bit by writing to the register. The value written to this bit is not important.</p></td></tr><tr height="40.00px"><td><p class="Body">read/clear by read (rc_r)</p></td><td><p class="Body">Software can read this bit. Reading this bit automatically clears it to 0. Writing this bit has no effect on the bit value.</p></td></tr><tr height="40.00px"><td><p class="Body">read/set by read (rs_r)</p></td><td><p class="Body">Software can read this bit. Reading this bit automatically sets it to 1. Writing this bit has no effect on the bit value.</p></td></tr><tr height="40.00px"><td><p class="Body">read/set (rs)</p></td><td><p class="Body">Software can read as well as set this bit. Writing 0 has no effect on the bit value.</p></td></tr><tr height="40.00px"><td><p class="Body">read/write once (rwo)</p></td><td><p class="Body">Software can only write once to this bit and can also read it at any time. Only a reset can return the bit to its reset value.</p></td></tr><tr height="20.79px"><td><p class="Body">toggle (t)</p></td><td><p class="Body">The software can toggle this bit by writing 1. Writing 0 has no effect.</p></td></tr><tr height="40.00px"><td><p class="Body">read-only write trigger (rt_w1)</p></td><td><p class="Body">Software can read this bit. Writing 1 triggers an event but has no effect on the bit value.</p></td></tr><tr height="20.79px"><td><p class="Body">Reserved (Res.)</p></td><td><p class="Body">Reserved bit, must be kept at reset value.</p></td></tr><tr data-conditional="rm0477_viper,rm0533_h7power" height="24.00px" style="display: none"><td data-conditional="rm0477_viper,rm0533_h7power" style="display: none"></td><td data-conditional="rm0477_viper,rm0533_h7power" style="display: none"></td></tr></table></div>


## 1.3 Register reset value

Bits (binary notation) or bits nibbles (hexadecimal notation) of which the reset value is undefined are marked as X.

Bits (binary notation) or bits nibbles (hexadecimal notation) of which the reset value is unmodified are marked as U.

## 1.4 Glossary

This section gives a brief definition of acronyms and abbreviations used in this document:

- Word: data of 32-bit length.
- Half-word: data of 16-bit length.
- Byte: data of 8-bit length.
- Option bytes: device configuration bits stored in the flash memory.
- AHB: advanced high-performance bus.

## 1.5 Availability of peripherals

For availability of peripherals and their number across all devices, refer to the particular device datasheet.

[^a]: This is an exhaustive list of all abbreviations applicable to STMicroelectronics microcontrollers, some of them may not be used in the current document.
