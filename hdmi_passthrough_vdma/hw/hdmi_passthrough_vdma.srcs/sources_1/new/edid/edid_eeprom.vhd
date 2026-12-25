library IEEE;
use IEEE.STD_LOGIC_1164.ALL;

entity edid_eeprom is
   port (
      SampleClk : in    std_logic;
      sRst      : in    std_logic;
      aSDA      : inout std_logic;
      aSCL      : inout std_logic
   );
end entity edid_eeprom;

architecture rtl of edid_eeprom is
begin
   EEPROM : entity work.EEPROM_8b
      generic map (
         kSampleClkFreqInMHz => 100,
         kSlaveAddress       => "1010000",
         kAddrBits           => 7,
         kWritable           => false,
         kInitFileName       => "1080_edid.txt"
      )
      port map (
         SampleClk => SampleClk,
         sRst      => sRst,
         aSDA      => aSDA,
         aSCL      => aSCL
      );
end architecture rtl;
