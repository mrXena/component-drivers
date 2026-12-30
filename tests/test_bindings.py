#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""Chip-specific HardTree constraints using the framework's compiler fixture."""

import unittest

from ci.common.fixtures import BindingFixture, package_root
from ci.dependencies import REPOSITORIES


class DriverBindings(BindingFixture, unittest.TestCase):
    """Binding constraints for the packages in component-drivers."""

    def test_individual_installations(self) -> None:
        """Check every package installs its source, binding and guide."""
        for name in REPOSITORIES["component-drivers"]["packages"]:
            with self.subTest(package=name):
                folder = package_root(name) / "components" / name
                self.assertTrue(list(folder.glob("*.c")))
                self.assertTrue(list(folder.glob("*.binding.toml")))
                self.assertTrue((folder / "README.md").is_file())

    def test_pca9685_binding_matches_driver_limits(self) -> None:
        """Check PCA9685 address and oscillator limits."""
        bindings = self._load_repo_bindings((
            "components/pca9685/pwm_pca9685.binding.toml",
            "drivers/pwm/pwm-controller.binding.toml",
            "platform/drivers/i2c/i2c.binding.toml",
        ))
        # Each case is (address, oscillator-hz, expected valid).
        for addr, oscillator, ok in (
            (0x3f, None, False), (0x40, None, True), (0x6f, None, True),
            (0x70, None, False), (0x71, None, True), (0x77, None, True),
            (0x78, None, False), (0x7f, None, False),
            (0x40, 999999, False), (0x40, 1000000, True),
            (0x40, 50000000, True), (0x40, 50000001, False),
        ):
            with self.subTest(addr=addr, oscillator=oscillator):
                extra = (f"oscillator-hz = <{oscillator}>;"
                         if oscillator is not None else "")
                hts = f"""
/dts-v1/;
/ {{
    i2c0: i2c0 {{
        compatible = "win,i2c";
    }};
    pwm0 {{
        compatible = "pwm,pca9685";
        i2c = <&i2c0>;
        addr = <{addr}>;
        {extra}
    }};
}};
"""
                result = self._compile(
                    hts, bindings, require_binding=True, strict_bindings=True)
                self.assertEqual(result.ok, ok,
                                 result.diagnostics.format_all())

    def test_mcp23x17_binding_bus_specific_address(self) -> None:
        """Check MCP23x17 address limits depend on the selected bus."""
        bindings = self._load_repo_bindings((
            "components/mcp23x17/gpio_mcp23x17.binding.toml",
            "drivers/gpio/gpio-controller.binding.toml",
            "platform/drivers/i2c/i2c.binding.toml",
            "platform/drivers/spi/spi.binding.toml",
        ))
        # Each case is (bus property, ((address, expected valid), ...)).
        for bus, addresses in (
            ("spi = <&spi0 0>;", ((0, True), (7, True), (8, False),
                                  (0x20, False), (0x27, False))),
            ("i2c = <&i2c0>;", ((0, False), (7, False), (0x1f, False),
                                (0x20, True), (0x27, True), (0x28, False))),
            ("", ((0, False),)),
            ("i2c = <&i2c0>; spi = <&spi0 0>;", ((0, False),)),
        ):
            for addr, ok in addresses:
                with self.subTest(bus=bus, addr=addr):
                    hts = f"""
/dts-v1/;
/ {{
    i2c0: i2c0 {{
        compatible = "win,i2c";
    }};
    spi0: spi0 {{
        compatible = "win,spi";
    }};
    exp0 {{
        compatible = "gpio,mcp23x17";
        {bus}
        addr = <{addr}>;
    }};
}};
"""
                    result = self._compile(
                        hts, bindings, require_binding=True,
                        strict_bindings=True)
                    self.assertEqual(result.ok, ok,
                                     result.diagnostics.format_all())

        # Check the address property is required.
        missing_addr_hts = """
/dts-v1/;
/ {
    spi0: spi0 {
        compatible = "win,spi";
    };
    exp0 {
        compatible = "gpio,mcp23x17";
        spi = <&spi0 0>;
    };
};
"""
        result = self._compile(missing_addr_hts, bindings)
        self.assertFalse(result.ok)
        self.assertIn("missing required property 'addr'",
                      result.diagnostics.format_all())
