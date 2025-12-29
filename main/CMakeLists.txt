idf_component_register(SRCS "epaper_viewer.cpp" "EPD_7in3e.c" "../lib/Config/DEV_Config.c"  "../lib/Config/sysfs_gpio.c" "sysfs_software_spi.c" "GUI_BMPfile.c" "GUI_Paint.c" "../lib/Fonts/font12.c" "../lib/Fonts/font16.c" "../lib/Fonts/font20.c" "../lib/Fonts/font24.c" "../lib/Fonts/font8.c"
	INCLUDE_DIRS "../lib/e-Paper" "../lib/Config" "../lib/GUI" "../lib/Fonts")
