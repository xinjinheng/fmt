#include "fmt/custom_locale.h"
#include "fmt/format.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

using namespace fmt;

TEST(CustomLocaleTest, DefaultLocale) {
  custom_locale_ref loc;
  
  EXPECT_EQ(loc.thousands_sep(), ',');
  EXPECT_EQ(loc.decimal_point(), '.');
  EXPECT_EQ(loc.grouping(), "\3\3");
  EXPECT_EQ(loc.positive_sign(), '+');
  EXPECT_EQ(loc.negative_sign(), '-');
  EXPECT_EQ(loc.currency_symbol(), "$");
  EXPECT_EQ(loc.currency_sep(), ' ');
  EXPECT_EQ(loc.percent_sign(), '%');
}

TEST(CustomLocaleTest, PredefinedLocales) {
  // Test English (US)
  custom_locale_ref en_us = custom_locale_ref::from_name("en_US");
  EXPECT_EQ(en_us.thousands_sep(), ',');
  EXPECT_EQ(en_us.decimal_point(), '.');
  
  // Test German (Germany)
  custom_locale_ref de_de = custom_locale_ref::from_name("de_DE");
  EXPECT_EQ(de_de.thousands_sep(), '.');
  EXPECT_EQ(de_de.decimal_point(), ',');
  
  // Test Chinese (China)
  custom_locale_ref zh_cn = custom_locale_ref::from_name("zh_CN");
  EXPECT_EQ(zh_cn.thousands_sep(), ',');
  EXPECT_EQ(zh_cn.decimal_point(), '.');
}

TEST(CustomLocaleTest, CustomLocale) {
  custom_locale_data data;
  data.thousands_sep = ' ';
  data.decimal_point = ',';
  data.grouping = "\3";
  data.positive_sign = "+";
  data.negative_sign = "-";
  data.currency_symbol = "€";
  data.currency_sep = ' ';
  data.percent_sign = "%";
  
  custom_locale_ref loc(data);
  
  EXPECT_EQ(loc.thousands_sep(), ' ');
  EXPECT_EQ(loc.decimal_point(), ',');
  EXPECT_EQ(loc.grouping(), "\3");
  EXPECT_EQ(loc.positive_sign(), "+\0");
  EXPECT_EQ(loc.negative_sign(), "-\0");
  EXPECT_EQ(loc.currency_symbol(), "€\0");
  EXPECT_EQ(loc.currency_sep(), ' ');
  EXPECT_EQ(loc.percent_sign(), "%\0");
}

TEST(CustomLocaleTest, GlobalLocale) {
  // Set custom global locale
  custom_locale_data data;
  data.thousands_sep = ' ';
  data.decimal_point = ',';
  data.currency_symbol = "£";
  
  custom_locale_ref loc(data);
  custom_locale_ref::set_global(loc);
  
  // Get global locale
  custom_locale_ref global = custom_locale_ref::get_global();
  
  EXPECT_EQ(global.thousands_sep(), ' ');
  EXPECT_EQ(global.decimal_point(), ',');
  EXPECT_EQ(global.currency_symbol(), "£\0");
}

TEST(CustomLocaleTest, FormatLocalized) {
  custom_locale_data data;
  data.thousands_sep = ' ';
  data.decimal_point = ',';
  data.grouping = "\3";
  
  custom_locale_ref loc(data);
  
  // Test integer formatting
  EXPECT_EQ(format_localized(loc, "{}, {}", 1234567, -890123), "1 234 567, -890 123");
  
  // Test floating-point formatting
  EXPECT_EQ(format_localized(loc, "{:.2f}, {:.4f}", 1234.567, -8901.2345), "1 234,57, -8 901,2345");
  
  // Test currency formatting
  data.currency_symbol = "€";
  data.currency_sep = ' ';
  custom_locale_ref loc_with_currency(data);
  EXPECT_EQ(format_localized(loc_with_currency, "{:L$}", 1234.567), "€ 1 234,57");
  
  // Test percent formatting
  EXPECT_EQ(format_localized(loc, "{:L%}", 0.123456), "12,35%");
}

int main(int argc, char** argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
