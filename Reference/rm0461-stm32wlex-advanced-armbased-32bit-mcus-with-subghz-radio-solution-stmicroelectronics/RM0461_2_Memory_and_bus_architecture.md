# 2 Memory and bus architecture

The following definition is used in this section:

- CPU = Arm Cortex-M4 with MPU and DSP

## 2.1 System architecture

The main system consists of a 32-bit multilayer AHB bus matrix that interconnects the following masters and slaves:

- Five masters:
<br>- CPU core I-bus
<br>- CPU core D-bus
<br>- CPU core S-bus
<br>- DMA1
<br>- DMA2
- Eight slaves:
<br>- Internal flash memory on the CPU Code bus
<br>- Internal flash memory on CPU DCode bus
<br>- Internal SRAM1 (up to 32 Kbytes, size depending on the device, refer to the datasheet)
<br>- Internal SRAM2 (up to 32 Kbytes, size depending on the device, refer to the datasheet)
<br>- AHB1 peripherals including AHB to APB bridges and APB peripherals (connected to APB1 and APB2)
<br>- AHB2 peripherals
<br>- AHB3 peripherals including AHB to APB bridges and APB peripherals (connected to APB3)

The bus matrix provides access from a master to a slave, enabling concurrent access and efficient operation even when several high-speed peripherals work simultaneously.

This architecture is shown in the figure below.

#### Figure 1. System architecture![](RM0461_287.svg)

### 2.1.1 S0: CPU I-bus

This bus connects the instruction bus of the CPU core to the bus matrix. This bus is used by the core to fetch instructions. The targets of this bus are the internal flash memory, SRAM1and SRAM2.

### 2.1.2 S1: CPU D-bus

This bus connects the data bus of the CPU core to the bus matrix. This bus is used by the core for literal load and debug access. The targets of this bus are the internal flash memory, SRAM1 and SRAM2.

### 2.1.3 S2: CPU S-bus

This bus connects the system bus of the CPU core to the bus matrix. This bus is used by the core to access data located in a peripheral or SRAM area. The targets of this bus are the SRAM1, SRAM2, the AHB1 peripherals including the APB1 and APB2 peripherals, the AHB2 peripherals and the AHB3 peripherals including the APB3.

### 2.1.4 S4, S5: DMA-bus

These buses connect the AHB master interface of the DMAs to the bus matrix.The targets of this bus are the internal flash memory, SRAM1, SRAM2 the AHB1 peripherals including the APB1 and APB2 peripherals, the AHB2 peripherals and the AHB3 peripherals including the APB3 peripherals.

#### AHB/APB bridges

The two bridges AHB to APB1 and AHB to ABP2 provide full synchronous connections between the AHB1 and the two APB buses, allowing flexible selection of the peripheral frequency.

The bridge AHB to APB3 provides full synchronous connections between the AHB and the APB bus, allowing flexible selection of the frequency between the AHB and peripherals.

Refer to [Section 2.4.2: Memory map and register boundary addresses](RM0461_2_4_2_Memory_map_and_register_boundary_addresses.md#XREF_58655__18_15_1_Memory_map_and_register_boundary_addresses3) for the address mapping of the peripherals connected to this bridge.

After each device reset, all peripheral clocks are disabled, except for the SRAM1/2 and the flash memory interface. Before using a peripheral, its clock must be enabled in the RCC\_AHBxENR and RCC\_APBxENR registers.

**Note:**

When a 16- or 8-bit access is performed on an APB register, the access is transformed into a 32-bit access: the bridge duplicates the 16- or 8-bit data to feed the 32-bit vector.

## 2.2 Boot configuration

Three different CPU boot modes can be selected through the BOOT0 pin and nBOOT1 bit in the user options.

Boot is furthermore conditioned by the CPU boot lock enable and the user flash memory empty check, as shown in the table below.


<div align="center"><table class="TableTitle"><caption class="TableCap"><h4 class="TableCap" id="1498840">Table 1. <a id="mode2" name="XREF_51014__Table_3__Single_core_device_Boot_mode2">Device boot mode</a></h4></caption><col width="35.91px"/><col width="35.91px"/><col width="35.91px"/><col width="35.91px"/><col width="35.91px"/><col width="35.91px"/><col width="35.91px"/><col width="362.80px"/><thead><tr height="28.00px"><th colspan="5"><p class="TableHeadC"><a id="1498856" name="4949_TableHeadC_1498856"></a>Boot mode selection</p></th><th rowspan="2"><p class="TableHeadC">Valid options</p></th><th rowspan="2"><p class="TableHeadC">User Flash empty</p></th><th rowspan="2"><p class="TableHeadC">CPU aliasing space</p></th></tr><tr height="113.39px"><th><p class="TableHeadC">nBOOT1 option</p></th><th><p class="TableHeadC">nBOOT0 option</p></th><th><p class="TableHeadC">PH3/BOOT0 </p></th><th><p class="TableHeadC">nSWBOOT0 option</p></th><th><p class="TableHeadC">BOOT_LOCK</p></th></tr></thead><tr height="22.67px"><td rowspan="4"><p class="TableBodyC">x</p></td><td rowspan="2"><p class="TableBodyC">x</p></td><td><p class="TableBodyC">0</p></td><td><p class="TableBodyC">1</p></td><td rowspan="4"><p class="TableBodyC">x</p></td><td rowspan="4"><p class="TableBodyC">No</p></td><td rowspan="4"><p class="TableBodyC">x</p></td><td><p class="TableBodyC">Hold</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">1</p></td><td><p class="TableBodyC">1</p></td><td><p class="TableBodyC">SRAM1 boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">1</p></td><td rowspan="2"><p class="TableBodyC">x</p></td><td><p class="TableBodyC">0</p></td><td><p class="TableBodyC">Hold</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">0</p></td><td><p class="TableBodyC">0</p></td><td><p class="TableBodyC">SRAM1 boot</p></td></tr><tr height="22.67px"><td rowspan="2"><p class="TableBodyC">x</p></td><td rowspan="5"><p class="TableBodyC">x</p></td><td rowspan="2"><p class="TableBodyC">0</p></td><td rowspan="5"><p class="TableBodyC">1</p></td><td rowspan="4"><p class="TableBodyC">0</p></td><td rowspan="10"><p class="TableBodyC">Yes</p></td><td><p class="TableBodyC">0</p></td><td><p class="TableBodyC">User Flash boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">1</p></td><td><p class="TableBodyC">System Flash boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">1</p></td><td rowspan="2"><p class="TableBodyC">1</p></td><td rowspan="3"><p class="TableBodyC">x</p></td><td><p class="TableBodyC">System Flash boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">0</p></td><td><p class="TableBodyC">SRAM1 boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">x</p></td><td><p class="TableBodyC">x</p></td><td><p class="TableBodyC">1</p></td><td><p class="TableBodyC">User Flash boot</p></td></tr><tr height="22.67px"><td rowspan="2"><p class="TableBodyC">x</p></td><td rowspan="2"><p class="TableBodyC">1</p></td><td rowspan="5"><p class="TableBodyC">x</p></td><td rowspan="5"><p class="TableBodyC">0</p></td><td rowspan="4"><p class="TableBodyC">0</p></td><td><p class="TableBodyC">0</p></td><td><p class="TableBodyC">User Flash boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">1</p></td><td><p class="TableBodyC">System Flash boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">1</p></td><td rowspan="2"><p class="TableBodyC">0</p></td><td rowspan="3"><p class="TableBodyC">x</p></td><td><p class="TableBodyC">System Flash boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">0</p></td><td><p class="TableBodyC">SRAM1 boot</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">x</p></td><td><p class="TableBodyC">x</p></td><td><p class="TableBodyC">1</p></td><td><p class="TableBodyC">User Flash boot</p></td></tr></table></div>


Values on BOOT0 and BOOT1 are latched after a reset. It is up to the user to provide the correct value for the required boot mode.

BOOT0 and BOOT1 are also re-sampled when exiting Standby mode. Consequently they must be kept in the required boot mode. After the startup delay, the CPU fetches the top-of-stack from address 0x0000 0000, then starts code execution from the boot memory at 0x0000 0004.

Depending on the selected boot mode, main flash memory, system flash memory and SRAM1 are accessible as follows:

- Boot from main flash memory

The main flash memory is aliased in the CPU boot memory space at address 0x0000 0000 and is also still accessible from its physical address 0x0800 0000. In other words, the flash memory contents can be accessed starting from address 0x0000 0000 or 0x0800 0000.

- Boot from system flash memory

The system flash memory is aliased in the CPU boot memory space at address 0x0000 0000 and is also still accessible from its physical address 0x1FFF 0000.

- Boot from SRAM memory

The SRAM memory is aliased in the CPU boot memory space at address 0x0000 0000 and is also still accessible from its physical address 0x2000 0000.

#### CPU SRAM physical remap

Following CPU boot, the application software can modify the memory map at address 0x0000 0000. This modification is performed by programming the SYSCFG memory remap register (SYSCFG\_MEMRMP) in the SYSCFG controller.

The following memories can be remapped:

- Main flash memory
- System flash memory
- SRAM memory

#### Embedded bootloader

The embedded bootloader is located in the system flash memory, programmed by STMicroelectronics during production. It is used to program the flash memory using one of the following device interfaces:

- USART1 on pins PA9 and PA10
- USART2 on pins PA2 and PA3
- SPI1 on pins PA4, PA5, PA6 and PA7
- SPI2S2 on pins PB12, PB13, PB14 and PB15

The embedded bootloader runs on the CPU and can be used to load content in memory areas.

## 2.3 SRAM erase

SRAM1, SRAM2 and PKA SRAM provide an SRAM erase feature.

These SRAMs are erased under the conditions detailed in the table below.

 


<div align="center"><table class="TableTitle"><caption class="TableCap"><h4 class="TableCap" id="1077802">Table 2. SRAM erase conditions</h4></caption><col width="271.46px"/><col width="114.24px"/><col width="114.24px"/><col width="114.24px"/><thead><tr height="28.00px"><th><p class="TableHeadC">Condition</p></th><th><p class="TableHeadC">SRAM1<a id="1" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_1"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_1"><sup>1</sup></a></p></th><th><p class="TableHeadC">SRAM2<a href="#XREF_60720__1__An_ongoing_SRAM1_or_SRAM2_erase_can_be_monitored_b2" style="font-family : Arial ; font-weight:Bold;font-style:normal;font-size : 9.00pt;text-decoration:none;font-kerning:normal;text-transform:none;font-stretch:normal;color:#000000;background-color:transparent;letter-spacing : 0.00em;">(1)</a><sup></sup></p></th><th><p class="TableHeadC">PKA SRAM<a id="2" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_2"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_2"><sup>2</sup></a></p></th></tr></thead><tr height="22.67px"><td><p class="TableBodyC">System reset<a id="3" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_3"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_3"><sup>3</sup></a> (user option SRAM_RST = 1)</p></td><td><p class="TableBodyC">Retained</p></td><td><p class="TableBodyC">Retained</p></td><td><p class="TableBodyC">Hardware erased</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">System reset (user option SRAM_RST = 0)</p></td><td><p class="TableBodyC">Hardware erased</p></td><td><p class="TableBodyC">Hardware erased</p></td><td><p class="TableBodyC">Hardware erased</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">OBL with invalid user options</p></td><td><p class="TableBodyC">Hardware erased</p></td><td><p class="TableBodyC">Hardware erased</p></td><td><p class="TableBodyC">Hardware erased</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">RDP regression from 1 to 0, on OPTSTRT.</p></td><td><p class="TableBodyC">Hardware erased<a id="4" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_4"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_4"><sup>4</sup></a></p></td><td><p class="TableBodyC">Hardware erased</p></td><td><p class="TableBodyC">Hardware erased</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">Tamper<a id="5" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_5"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_5"><sup>5</sup></a></p></td><td><p class="TableBodyC">Retained</p></td><td><p class="TableBodyC">Hardware erased</p></td><td><p class="TableBodyC">Hardware erased</p></td></tr><tr height="22.67px"><td><p class="TableBodyC">SYSCFG_SCSR SRAM2ER</p></td><td><p class="TableBodyC">Retained</p></td><td><p class="TableBodyC">Hardware erased</p></td><td><p class="TableBodyC">Retained</p></td></tr></table><div class="Table_FootNotes"><p class="TableFootnote"><a id="1" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_1"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_1">1.</a><a id="b2" name="XREF_60720__1__An_ongoing_SRAM1_or_SRAM2_erase_can_be_monitored_b2">An ongoing SRAM1 or SRAM2 erase can be monitored by SYSCFG_SCSR.SRAMBSY flag.</a></p><p class="TableFootnote"><a id="2" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_2"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_2">2.</a>An ongoing PKA SRAM erase can be monitored by SYSCFG_SCSR.PKASRAMBSY flag.</p><p class="TableFootnote"><a id="3" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_3"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_3">3.</a>POR, NRST, and wake-up from Standby.</p><p class="TableFootnote"><a id="4" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_4"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_4">4.</a>For more details, see <span data-conditional="rm0461_bee"><a href="Embedded_flash_memory_%28FLASH%29.htm#XREF_14299__Table_12__RDP_regression_from_level_1_to_level_0_and_memory4" style="font-family : Arial ; font-weight:normal;font-style:Italic;font-size : 8.00pt;font-kerning:normal;font-stretch:normal;color:#0000ff;background-color:transparent;letter-spacing : 0.00em;">Table 12: RDP regression from level 1 to level 0 and memory erase</a></span>.</p><p class="TableFootnote"><a id="5" name="Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTH_5"></a><a href="#Bee%20SYSARCHI%20UserSpec_Bee%20SYSARCHI%20UserSpec_FTB_5">5.</a>To be able to debug without SRAM erase on tamper, especially ITAM6 debug access, the tamper erase must be disabled in the TAMP by firmware.</p></div></div>

