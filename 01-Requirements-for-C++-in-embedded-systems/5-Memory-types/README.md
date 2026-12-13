# Memory types in embedded systems
We can divide memory types in embedded systems into **Volatile** and **Non-volatile** memories:

- Volatile: loses data when power is off
- Non-volatile: keeps data when power is off

In terms of how memory is accessed, sequential access (like in magnetic tapes) means the data has to be read one piece at a time in order. In contrast, **random access** (which evolved as an improvement over sequential access) lets the system go straight to any piece of data, which is much faster and more efficient.

In terms of Reading/Writing from/to memory, we can divide the memories into **ROM** (Read Only Memory) and **RAM** (Random Access Memory). We are able to read and write from/to RAM. However in ROM we usually write data only once and then we can only read data. Although the naming convention does not imply, **RAM is volatile** and **ROM is usually non-volatile**. ROM is originally designed to be written once and read many times. Today, types like EEPROM and Flash can be electrically re-written, though more slowly and less frequently than RAM. 

- Examples of **ROM**: **PROM**, **EPROM**, **EEPROM**, **FLASH**
  - Note that **SD cards** and **SSD** memories are two types of Flash memories.
- Examples of **RAM**: **SRAM**, **DRAM** (DDR memories)

| Memory type| storage | Examples| 
-------------|---------|-------------------------
| ROM | Non-Volatile (read) | PROM, EPROM, EEPROM, FLASH
| RAM | Volatile  | SRAM, DRAM (DDR memories)

|Memory type | examples | usage
-------------|----------|--------------
| FLASH (non-volatile)     | MCU internal Flash, SD cards, SSDs | Storing firmware, file systems, or OS images
| SRAM (volatile)  | MCU internal RAM, CPU caches | Small amounts of memory with very fast access (stack, heap, caches, runtime variables)
| DRAM (volatile)  | DDR memories | slower than SRAM, good for storing larger data like images or video frames

<div align="center">
  <img src="../../Images/dram.png" width="200" height="400"/>
  <p><strong>Figure 1:</strong> DRAM cell structure with periodic refreshing of capacitors</p>
</div >

<div align="center">
  <img src="../../Images/sram.png" width="300" height="400"/>
  <p><strong>Figure 2:</strong> SRAM cell structure </p>
</div >

## On a microcontroller

An STM32F767 has 2 MB of internal Flash for the program and 512 KB of internal SRAM (plus 16 KB of ITCM RAM). It has no DRAM; external SDRAM can be added through the FMC controller, which is what boards with a camera or a display do to hold frame buffers. An embedded Linux board (for example a Zynq or a Raspberry Pi) instead runs from DDR DRAM and stores its OS on an SD card or eMMC Flash.

Note that *volatile memory* (loses data without power) and the C++ keyword `volatile` ([1-Volatile](../1-Volatile/README.md)) are unrelated, despite the name.

