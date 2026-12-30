/**
 * @copyright (c) 2026, MacRsh
 *
 * @license SPDX-License-Identifier: Apache-2.0
 */

#include <mrX/tests/mr_test.h>
#if defined(MR_USE_TEST)
#include <mrX/platform/mr_platform.h>
#if defined(MR_USE_DRIVER_GPIO) && defined(MR_USE_DRIVER_I2C)

MR_TEST(external_drivers, pca9555_registers) {
    mr_driver_t *bus;
    mr_driver_t *gpio;
    mr_sim_i2c_eeprom_t chip;
    mr_uint8_t registers[8] = {0x34, 0x12, 0, 0, 0, 0, 0xff, 0xff};
    mr_uint32_t mask = 0;

    /* Find the PCA9555 and its I2C bus */
    bus = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_i2c));
    gpio = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_pca));

    /* Attach a simulated register file */
    MR_TEST_ASSERT_EQ_INT(mr_sim_i2c_eeprom_attach(bus, &chip, 0x20, registers,
                                                   sizeof(registers), 1U),
                          0);

    /* Check input port read */
    MR_TEST_EXPECT_EQ_INT(mr_gpio_port_read(gpio, &mask), sizeof(mask));
    MR_TEST_EXPECT_EQ_UINT(mask, 0x1234U);

    /* Check output update and direction register */
    MR_TEST_EXPECT_EQ_INT(
        mr_gpio_output(gpio, 9, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_HIGH), 0);
    MR_TEST_EXPECT_EQ_UINT(registers[3], 2U);
    MR_TEST_EXPECT_EQ_UINT(registers[7], 0xfdU);

    /* Check detached device fails */
    MR_TEST_EXPECT_EQ_INT(mr_sim_i2c_detach(bus, 0x20, MR_FALSE), 0);
    MR_TEST_EXPECT_EQ_INT(mr_gpio_port_read(gpio, &mask), -MR_ENOENT);
}
#endif /* defined(MR_USE_DRIVER_GPIO) && defined(MR_USE_DRIVER_I2C) */
#endif /* defined(MR_USE_TEST) */
