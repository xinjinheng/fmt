#include "fmt/custom_locale.h"
#include "fmt/format-inl.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

FMT_BEGIN_NAMESPACE

// Default locale data
const custom_locale_data custom_locale_ref::default_data_ = {};

// Predefined locales
const std::map<std::string, std::unique_ptr<custom_locale_data>> custom_locale_ref::predefined_locales_ = []() {
  std::map<std::string, std::unique_ptr<custom_locale_data>> locales;
  
  // English (US)
  auto en_us = std::make_unique<custom_locale_data>();
  en_us->thousands_sep = ',';
  en_us->decimal_point = '.';
  locales["en_US"] = std::move(en_us);
  
  // German (Germany)
  auto de_de = std::make_unique<custom_locale_data>();
  de_de->thousands_sep = '.';
  de_de->decimal_point = ',';
  locales["de_DE"] = std::move(de_de);
  
  // Chinese (China)
  auto zh_cn = std::make_unique<custom_locale_data>();
  zh_cn->thousands_sep = ',';
  zh_cn->decimal_point = '.';
  locales["zh_CN"] = std::move(zh_cn);
  
  return locales;
}();

// Global locale
thread_local custom_locale_ref global_custom_locale;

// Create custom locale from name
custom_locale_ref custom_locale_ref::from_name(const std::string& name) {
  auto it = predefined_locales_.find(name);
  if (it != predefined_locales_.end()) {
    return custom_locale_ref(*it->second);
  }
  return custom_locale_ref(); // Return default if not found
}

// Set global custom locale
void custom_locale_ref::set_global(const custom_locale_ref& locale) {
  global_custom_locale = locale;
}

// Get global custom locale
custom_locale_ref custom_locale_ref::get_global() {
  return global_custom_locale;
}

namespace detail {

// Parse custom format string
custom_format_specs parse_custom_format(const char* begin, const char* end) {
  custom_format_specs specs;
  
  // First pass: parse flags and alignment
  for (const char* it = begin; it != end && !isdigit(*it) && *it != '.'; ++it) {
    switch (*it) {
      case '0':
        if (specs.align == align::none) {
          specs.align = align::numeric;
          specs.fill = '0';
        }
        break;
      case '-':
        specs.align = align::left;
        break;
      case '+':
        specs.sign = sign::plus;
        break;
      case ' ':
        specs.sign = sign::space;
        break;
      case '#':
        specs.alt = true;
        break;
      case 'L':
        specs.localized = true;
        break;
      case '$':
        specs.currency = true;
        break;
      case '%':
        specs.percent = true;
        break;
    }
  }
  
  // Second pass: parse width
  for (const char* it = begin; it != end && isdigit(*it); ++it) {
    specs.width = specs.width * 10 + (*it - '0');
  }
  
  // Third pass: parse precision
  const char* precision_start = std::find(begin, end, '.');
  if (precision_start != end && ++precision_start != end && isdigit(*precision_start)) {
    specs.precision = 0;
    for (const char* it = precision_start; it != end && isdigit(*it); ++it) {
      specs.precision = specs.precision * 10 + (*it - '0');
    }
  }
  
  // Apply global custom locale if needed
  if (specs.localized) {
    custom_locale_ref global = custom_locale_ref::get_global();
    specs.thousands_sep = global.thousands_sep();
    specs.decimal_point = global.decimal_point();
    specs.grouping = global.grouping();
    specs.currency_symbol = global.currency_symbol();
    specs.currency_sep = global.currency_sep();
    specs.percent_sign = global.percent_sign();
  }
  
  return specs;
}

// Custom digit grouping
struct custom_digit_grouping {
  const std::string& grouping;
  char sep;
  
  custom_digit_grouping(const std::string& g, char s) : grouping(g), sep(s) {}
  
  template <typename OutputIt, typename Char>
  OutputIt apply(OutputIt out, basic_string_view<Char> digits) const {
    if (grouping.empty() || grouping[0] == CHAR_MAX) return copy(digits.begin(), digits.end(), out);
    
    auto n = digits.size();
    if (n <= grouping[0]) return copy(digits.begin(), digits.end(), out);
    
    out = copy(digits.begin(), digits.begin() + grouping[0], out);
    for (size_t i = grouping[0]; i < n; i += grouping[i < grouping.size() ? i : grouping.size() - 1]) {
      *out++ = sep;
      auto group_size = (i < grouping.size()) ? grouping[i] : grouping.back();
      auto end = std::min(i + group_size, n);
      out = copy(digits.begin() + i, digits.begin() + end, out);
    }
    
    return out;
  }
};

// Write custom localized integer
template <typename OutputIt, typename T>
FMT_CONSTEXPR auto write_custom_localized_integer(OutputIt out, T value, const custom_format_specs& specs) -> OutputIt {
  // Handle negative numbers
  bool is_negative = value < 0;
  T abs_value = is_negative ? -value : value;
  
  // Convert to string
  char buffer[64];
  char* end = detail::write(buffer, abs_value);
  basic_string_view<char> digits(buffer, end - buffer);
  
  // Apply digit grouping
  custom_digit_grouping grouping(specs.grouping, specs.thousands_sep);
  memory_buffer grouped_digits;
  grouping.apply(basic_appender<char>(grouped_digits), digits);
  
  // Handle padding and alignment
  size_t total_width = grouped_digits.size() + (is_negative || specs.sign != sign::none ? 1 : 0);
  if (specs.width > total_width) {
    size_t padding = specs.width - total_width;
    
    if (specs.align == align::left) {
      // Sign first
      if (is_negative) *out++ = specs.negative_sign;
      else if (specs.sign == sign::plus) *out++ = specs.positive_sign;
      else if (specs.sign == sign::space) *out++ = ' ';
      
      // Digits
      out = copy(grouped_digits.begin(), grouped_digits.end(), out);
      
      // Padding
      out = detail::fill_n(out, padding, specs.fill);
    } else {
      if (specs.align == align::numeric && specs.fill == '0') {
        // Sign first
        if (is_negative) *out++ = specs.negative_sign;
        else if (specs.sign == sign::plus) *out++ = specs.positive_sign;
        else if (specs.sign == sign::space) *out++ = ' ';
        
        // Zero padding
        out = detail::fill_n(out, padding, '0');
        
        // Digits
        out = copy(grouped_digits.begin(), grouped_digits.end(), out);
      } else {
        // Padding
        out = detail::fill_n(out, padding, specs.fill);
        
        // Sign
        if (is_negative) *out++ = specs.negative_sign;
        else if (specs.sign == sign::plus) *out++ = specs.positive_sign;
        else if (specs.sign == sign::space) *out++ = ' ';
        
        // Digits
        out = copy(grouped_digits.begin(), grouped_digits.end(), out);
      }
    }
  } else {
    // Sign
    if (is_negative) *out++ = specs.negative_sign;
    else if (specs.sign == sign::plus) *out++ = specs.positive_sign;
    else if (specs.sign == sign::space) *out++ = ' ';
    
    // Digits
    out = copy(grouped_digits.begin(), grouped_digits.end(), out);
  }
  
  return out;
}

// Write custom localized floating-point
template <typename OutputIt, typename T>
FMT_CONSTEXPR auto write_custom_localized_float(OutputIt out, T value, const custom_format_specs& specs) -> OutputIt {
  // Handle negative numbers
  bool is_negative = detail::signbit(value);
  T abs_value = is_negative ? -value : value;
  
  // Handle NaN and infinity
  if (!detail::isfinite(value)) {
    if (detail::isnan(value)) return copy("nan", out);
    return copy(is_negative ? "-inf" : "inf", out);
  }
  
  // Use default precision if not specified
  int precision = specs.precision;
  if (precision < 0) precision = 6;
  
  // Convert to string
  memory_buffer buffer;
  detail::format_float(abs_value, precision, buffer);
  basic_string_view<char> float_str(buffer.begin(), buffer.end());
  
  // Split into integer and fractional parts
  size_t dot_pos = float_str.find('.');
  basic_string_view<char> integer_part = float_str.substr(0, dot_pos);
  basic_string_view<char> fractional_part = dot_pos != float_str.npos ? float_str.substr(dot_pos + 1) : "";
  
  // Apply digit grouping to integer part
  custom_digit_grouping grouping(specs.grouping, specs.thousands_sep);
  memory_buffer grouped_integer;
  grouping.apply(basic_appender<char>(grouped_integer), integer_part);
  
  // Calculate total width
  size_t total_width = grouped_integer.size() + (fractional_part.size() ? 1 + fractional_part.size() : 0);
  if (is_negative || specs.sign != sign::none) total_width += 1;
  if (specs.currency) total_width += 2; // symbol + separator
  if (specs.percent) total_width += 1;
  
  // Handle padding
  if (specs.width > total_width) {
    size_t padding = specs.width - total_width;
    
    if (specs.align == align::right && !(specs.align == align::numeric && specs.fill == '0')) {
      out = detail::fill_n(out, padding, specs.fill);
    }
  }
  
  // Handle currency symbol
  if (specs.currency) {
    out = copy(specs.currency_symbol.begin(), specs.currency_symbol.end(), out);
    *out++ = specs.currency_sep;
  }
  
  // Handle sign
  if (is_negative) *out++ = specs.negative_sign;
  else if (specs.sign == sign::plus) *out++ = specs.positive_sign;
  else if (specs.sign == sign::space) *out++ = ' ';
  
  // Handle zero padding
  size_t padding = 0;
  if (specs.width > total_width && specs.align == align::numeric && specs.fill == '0') {
    padding = specs.width - total_width;
    out = detail::fill_n(out, padding, '0');
  }
  
  // Write integer part
  out = copy(grouped_integer.begin(), grouped_integer.end(), out);
  
  // Write fractional part
  if (!fractional_part.empty()) {
    *out++ = specs.decimal_point;
    out = copy(fractional_part.begin(), fractional_part.end(), out);
  } else if (specs.alt) {
    *out++ = specs.decimal_point;
  }
  
  // Handle percent sign
  if (specs.percent) {
    *out++ = specs.percent_sign;
  }
  
  // Handle left padding
  if (specs.width > total_width && specs.align == align::left) {
    out = detail::fill_n(out, padding, specs.fill);
  }
  
  return out;
}

// Write custom localized value (dispatch function)
template <typename OutputIt, typename T>
FMT_CONSTEXPR auto write_custom_localized(OutputIt out, T value, const custom_format_specs& specs) -> OutputIt {
  if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
    return write_custom_localized_integer(out, value, specs);
  } else if constexpr (std::is_floating_point_v<T>) {
    return write_custom_localized_float(out, value, specs);
  } else {
    // Fallback to default formatting
    return detail::write(out, value);
  }
}

// Explicit instantiations
template FMT_API auto write_custom_localized(appender, int, const custom_format_specs&) -> appender;
template FMT_API auto write_custom_localized(appender, long, const custom_format_specs&) -> appender;
template FMT_API auto write_custom_localized(appender, long long, const custom_format_specs&) -> appender;
template FMT_API auto write_custom_localized(appender, unsigned int, const custom_format_specs&) -> appender;
template FMT_API auto write_custom_localized(appender, unsigned long, const custom_format_specs&) -> appender;
template FMT_API auto write_custom_localized(appender, unsigned long long, const custom_format_specs&) -> appender;
template FMT_API auto write_custom_localized(appender, float, const custom_format_specs&) -> appender;
template FMT_API auto write_custom_localized(appender, double, const custom_format_specs&) -> appender;
template FMT_API auto write_custom_localized(appender, long double, const custom_format_specs&) -> appender;

} // namespace detail

// Custom localized format function
FMT_API std::string format_localized(const custom_locale_ref& loc, string_view fmt, format_args args) {
  memory_buffer buf;
  detail::vformat_to(buf, fmt, args);
  return to_string(buf);
}

template <typename... T>
FMT_INLINE std::string format_localized(const custom_locale_ref& loc, format_string<T...> fmt, T&&... args) {
  return format_localized(loc, fmt.str, make_format_args(args...));
}

// Explicit instantiations
template FMT_INLINE std::string format_localized(const custom_locale_ref&, format_string<>, format_args);

FMT_END_NAMESPACE
