#include <mrX/test/mr_test.h>
#include <mrX/platform/mr_platform.h>

static mr_err_t sample(void *priv, const mr_spi_msg_t *msgs, mr_size_t num) {
    const mr_uint8_t *tx = msgs[0].tx_buf;
    mr_uint8_t *rx = msgs[0].rx_buf;

    MR_IGNORE(priv);
    if (num != 1 || msgs[0].tx_len != 3 || msgs[0].rx_len != 3
        || tx[0] != 1 || tx[1] != 0xa0 || tx[2] != 0) {
        return -MR_EINVAL;
    }
    rx[0] = 0;
    rx[1] = 0xfe;
    rx[2] = 0xab;
    return 0;
}

MR_TEST(external_drivers, mcp3008_conversion) {
    mr_driver_t *bus = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_spi));
    mr_driver_t *adc = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_adc));
    mr_sim_spi_dev_t device = {.cs = 0, .transfer = sample};
    mr_adc_config_t config = {.ref = MR_ADC_REF_EXTERNAL_0, .gain = MR_ADC_GAIN_1};
    mr_uint16_t value = 0;
    mr_adc_seq_t seq = {.channels = 1U << 2, .resolution = 10,
                        .size = sizeof(value), .buf = &value};

    MR_TEST_ASSERT_EQ_INT(mr_sim_spi_attach(bus, &device), 0);
    MR_TEST_EXPECT_EQ_INT(mr_adc_configure(adc, 2, &config), 0);
    MR_TEST_EXPECT_EQ_INT(mr_adc_read(adc, &seq), sizeof(value));
    MR_TEST_EXPECT_EQ_UINT(value, 0x2abU);
    seq.resolution = 12;
    MR_TEST_EXPECT_EQ_INT(mr_adc_read(adc, &seq), -MR_EINVAL);
    MR_TEST_EXPECT_EQ_INT(mr_sim_spi_detach(bus, 0), 0);
}

MR_TEST(external_drivers, hc595_latch) {
    mr_driver_t *pins = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_gpio));
    mr_driver_t *out = MR_HT_DRIVER_FIND(MR_HT_LABEL(ext_output));
    mr_uint32_t mask = 0;
    mr_uint8_t level = 1;

    MR_TEST_ASSERT_EQ_INT(mr_gpio_output(out, 0, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_LOW), 0);
    MR_TEST_EXPECT_EQ_INT(mr_gpio_port_write(out, 0xa5U), sizeof(mask));
    MR_TEST_EXPECT_EQ_INT(mr_gpio_port_read(out, &mask), sizeof(mask));
    MR_TEST_EXPECT_EQ_UINT(mask, 0xa5U);
    MR_TEST_EXPECT_EQ_INT(mr_sim_gpio_get(pins, 5, &level), 0);
    MR_TEST_EXPECT_EQ_UINT(level, MR_GPIO_LEVEL_LOW);
}
