#ifndef FMT_CUSTOM_LOCALE_H_
#define FMT_CUSTOM_LOCALE_H_

#include "fmt/base.h"
#include "fmt/format.h"
#include <string>
#include <map>
#include <memory>

FMT_BEGIN_NAMESPACE

// Custom locale configuration for number formatting
struct FMT_API custom_locale_data {
  char thousands_sep = ',';
  char decimal_point = '.';
  char positive_sign = '+';
  char negative_sign = '-';
  std::string grouping = "\3";
  std::string currency_symbol = "$";
  char currency_sep = ' ';
  char percent_sign = '%';
};

// Custom locale reference
class FMT_API custom_locale_ref {
private:
  const custom_locale_data* data_;
  bool is_owned_ = false;
  
  static const custom_locale_data default_data_;
  static const std::map<std::string, std::unique_ptr<custom_locale_data>> predefined_locales_;
  
public:
  // Default constructor (uses default locale)
  constexpr custom_locale_ref() : data_(&default_data_) {}
  
  // Constructor from custom locale data
  explicit custom_locale_ref(const custom_locale_data& data) : data_(&data) {}
  
  // Constructor that takes ownership of data
  explicit custom_locale_ref(std::unique_ptr<custom_locale_data>&& data) 
    : data_(data.get()), is_owned_(true) {
    data.release();
  }
  
  // Copy constructor
  custom_locale_ref(const custom_locale_ref& other) {
    if (other.is_owned_) {
      data_ = new custom_locale_data(*other.data_);
      is_owned_ = true;
    } else {
      data_ = other.data_;
    }
  }
  
  // Move constructor
  custom_locale_ref(custom_locale_ref&& other) noexcept {
    data_ = other.data_;
    is_owned_ = other.is_owned_;
    other.data_ = &default_data_;
    other.is_owned_ = false;
  }
  
  // Destructor
  ~custom_locale_ref() {
    if (is_owned_) {
      delete data_;
    }
  }
  
  // Assignment operator
  custom_locale_ref& operator=(const custom_locale_ref& other) {
    if (this == &other) return *this;
    
    if (is_owned_) {
      delete data_;
    }
    
    if (other.is_owned_) {
      data_ = new custom_locale_data(*other.data_);
      is_owned_ = true;
    } else {
      data_ = other.data_;
    }
    
    return *this;
  }
  
  // Move assignment operator
  custom_locale_ref& operator=(custom_locale_ref&& other) noexcept {
    if (this == &other) return *this;
    
    if (is_owned_) {
      delete data_;
    }
    
    data_ = other.data_;
    is_owned_ = other.is_owned_;
    other.data_ = &default_data_;
    other.is_owned_ = false;
    
    return *this;
  }
  
  // Getters
  const custom_locale_data& data() const { return *data_; }
  char thousands_sep() const { return data_->thousands_sep; }
  char decimal_point() const { return data_->decimal_point; }
  char positive_sign() const { return data_->positive_sign; }
  char negative_sign() const { return data_->negative_sign; }
  const std::string& grouping() const { return data_->grouping; }
  const std::string& currency_symbol() const { return data_->currency_symbol; }
  char currency_sep() const { return data_->currency_sep; }
  char percent_sign() const { return data_->percent_sign; }
  
  // Static methods for predefined locales
  static custom_locale_ref from_name(const std::string& name);
  static void set_global(const custom_locale_ref& locale);
  static custom_locale_ref get_global();
};

// Custom format string parser
namespace detail {
  struct custom_format_specs {
    int width = 0;
    int precision = -1;
    char fill = ' ';
    fmt::align align = fmt::align::none;
    fmt::sign sign = fmt::sign::none;
    bool alt = false;
    bool localized = false;
    bool currency = false;
    bool percent = false;
    char decimal_point = '.';
    char thousands_sep = ',';
    std::string grouping = "\3";
    std::string currency_symbol = "$";
    char currency_sep = ' ';
    char percent_sign = '%';
  };
  
  FMT_API custom_format_specs parse_custom_format(const char* begin, const char* end);
}

// Custom localization formatting functions
namespace detail {
  template <typename OutputIt, typename T>
  FMT_CONSTEXPR auto write_custom_localized(OutputIt out, T value, const detail::custom_format_specs& specs) -> OutputIt;
}

FMT_END_NAMESPACE

#endif // FMT_CUSTOM_LOCALE_H_
