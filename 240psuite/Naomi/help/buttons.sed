# Makes the help pages of the Dreamcast version fit an arcade panel
s/#\([A-Z]\)A#/#\1B1#/g
s/#\([A-Z]\)B#/#\1B2#/g
s/#\([A-Z]\)X#/#\1B3#/g
s/#\([A-Z]\)Y#/#\1B4#/g
s/#\([A-Z]\)L#/#\1B5#/g
s/#\([A-Z]\)R#/#\1B6#/g
s/^A button/B1 button/
s/with the R$/with the B6/
s/[Tt]rigger/button/g
s/[Dd]-[Pp]ad or joystick/stick/
s/[Dd]-[Pp]ad/stick/g
# There is no vibration
s/^cue\. If a #YPurupuru.*/cue./
/^be used as well, it can be activated/,/button\.$/d
# The last page of the HCFR help is about the voltages of the Dreamcast
/^The #C714mV/,/more accurate/d
