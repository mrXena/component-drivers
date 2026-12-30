/**
 * @copyright (c) 2026, MacRsh
 *
 * @license SPDX-License-Identifier: Apache-2.0
 */

#include <mrX/tests/mr_test.h>
#if defined(MR_USE_TEST)
#include <mrX/platform/mr_platform.h>

#if defined(MR_USE_DRIVER_ADC) && defined(MR_USE_DRIVER_SPI)
/* Return the raw MCP3008 conversion frame for a single channel */
static mr_err_t mcp3008_transfer(void *priv, const mr_spi_msg_t *msgs,
                                 mr_size_t num) {
    const mr_uint8_t *tx;
    mr_uint8_t *rx;

    MR_IGNORE(priv);
    tx = msgs[0].tx_buf;
    rx = msgs[0].rx_buf;
    if (num != 1 || msgs[0].tx_len != 3 || msgs[0].rx_len != 3 || tx[0] != 1
        || tx[1] != 0xa0 || tx[2] != 0) {
        return -MR_EINVAL;
    }
    rx[0] = 0;
    rx[1] = 0xfe;
    rx[2] = 0xab;
    return 0;
}

MR_TEST(external_drivers, mcp3008_conversion) {
    mr_driver_t *bus;
    mr_driver_t *adc;
    mr_sim_spi_dev_t device = {.cs = 0, .transfer = mcp3008_transfer};
    mr_adc_config_t config
        = {.ref = MR_ADC_REF_EXTERNAL_0, .gain = MR_ADC_GAIN_1};
    mr_uint16_t value = 0;
    mr_adc_seq_t seq = {.channels = 1U << 2,
                        .resolution = 10,
                        .size = sizeof(value),
                        .buf = &value};

    /* Find the MCP3008 and its SPI bus */
    bus = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_spi));
    adc = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_adc));

    /* Attach and configure the device */
    MR_TEST_ASSERT_EQ_INT(mr_sim_spi_attach(bus, &device), 0);
    MR_TEST_EXPECT_EQ_INT(mr_adc_configure(adc, 2, &config), 0);

    /* Check 10-bit conversion */
    MR_TEST_EXPECT_EQ_INT(mr_adc_read(adc, &seq), sizeof(value));
    MR_TEST_EXPECT_EQ_UINT(value, 0x2abU);

    /* Check unsupported resolution */
    seq.resolution = 12;
    MR_TEST_EXPECT_EQ_INT(mr_adc_read(adc, &seq), -MR_EINVAL);

    /* Detach the device */
    MR_TEST_EXPECT_EQ_INT(mr_sim_spi_detach(bus, 0), 0);
}
#endif /* defined(MR_USE_DRIVER_ADC) && defined(MR_USE_DRIVER_SPI) */

#if defined(MR_USE_DRIVER_GPIO)
MR_TEST(external_drivers, hc595_latch) {
    mr_driver_t *pins;
    mr_driver_t *out;
    mr_uint32_t mask = 0;
    mr_uint8_t level = 1;

    /* Find the HC595 and its GPIO pins */
    pins = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_gpio));
    out = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_output));

    /* Write and read back the output port */
    MR_TEST_ASSERT_EQ_INT(
        mr_gpio_output(out, 0, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_LOW), 0);
    MR_TEST_EXPECT_EQ_INT(mr_gpio_port_write(out, 0xa5U), sizeof(mask));
    MR_TEST_EXPECT_EQ_INT(mr_gpio_port_read(out, &mask), sizeof(mask));
    MR_TEST_EXPECT_EQ_UINT(mask, 0xa5U);

    /* Check the latch clock stays low after the transfer */
    MR_TEST_EXPECT_EQ_INT(mr_sim_gpio_get(pins, 5, &level), 0);
    MR_TEST_EXPECT_EQ_UINT(level, MR_GPIO_LEVEL_LOW);
}
#endif /* defined(MR_USE_DRIVER_GPIO) */
#endif /* defined(MR_USE_TEST) */
