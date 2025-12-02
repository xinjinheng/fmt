// Formatting library for C++
//
// Copyright (c) 2012 - present, Victor Zverovich
// All rights reserved.
//
// For the license information refer to format.h.

#include "fmt/error.h"

FMT_BEGIN_NAMESPACE

// enhanced_format_error implementation
enhanced_format_error::enhanced_format_error(const char* message)
    : format_error(message) {}

enhanced_format_error::enhanced_format_error(const char* message, const format_error_context& context)
    : format_error(message) {}

enhanced_format_error::~enhanced_format_error() = default;

std::string enhanced_format_error::to_string() const {
  std::string result = what();
  if (const auto* ctx = get_context()) {
    result += ": ";
    result += ctx->get_context_info();
  }
  return result;
}

// format_error_context implementation
std::string format_error_context::get_context_info() const {
  std::string info;
  
  // Add format string context
  if (format_string_) {
    std::size_t start_pos = error_position_ > 10 ? error_position_ - 10 : 0;
    std::size_t end_pos = error_position_ + 10;
    
    // Find actual end of string
    std::size_t actual_end = 0;
    while (format_string_[actual_end] != '\0') {
      ++actual_end;
    }
    
    end_pos = std::min(end_pos, actual_end);
    
    info += fmt::format("at position {}: ", error_position_);
    
    // Add leading ellipsis if needed
    if (start_pos > 0) {
      info += "...";
    }
    
    // Add format string fragment
    info += std::string(format_string_ + start_pos, end_pos - start_pos);
    
    // Add trailing ellipsis if needed
    if (end_pos < actual_end) {
      info += "...";
    }
    
    // Add error marker
    info += fmt::format("\n{}", std::string(error_position_ - start_pos, ' ') + "^");
  }
  
  // Add argument information
  if (arg_index_ != static_cast<std::size_t>(-1)) {
    info += fmt::format("\nArgument {}: ", arg_index_);
    if (arg_type_) {
      info += fmt::format("type '{}'", arg_type_);
    }
    if (expected_type_) {
      info += fmt::format(" (expected: '{}')", expected_type_);
    }
  }
  
  // Add error code
  if (error_code_ != 0) {
    info += fmt::format("\nError code: {}", error_code_);
  }
  
  return info;
}

// Specialized exception types

format_invalid_type_error::format_invalid_type_error(
    const char* message, const format_error_context& context)
    : enhanced_format_error(message, context), context_(context) {}

format_invalid_type_error::~format_invalid_type_error() = default;

std::string format_invalid_type_error::to_string() const {
  std::string result = what();
  result += ": ";
  result += context_.get_context_info();
  return result;
}

format_out_of_memory_error::format_out_of_memory_error(
    const char* message, const format_error_context& context)
    : enhanced_format_error(message, context), context_(context) {}

format_out_of_memory_error::~format_out_of_memory_error() = default;

std::string format_out_of_memory_error::to_string() const {
  std::string result = what();
  result += ": ";
  result += context_.get_context_info();
  return result;
}

format_invalid_specifier_error::format_invalid_specifier_error(
    const char* message, const format_error_context& context)
    : enhanced_format_error(message, context), context_(context) {}

format_invalid_specifier_error::~format_invalid_specifier_error() = default;

std::string format_invalid_specifier_error::to_string() const {
  std::string result = what();
  result += ": ";
  result += context_.get_context_info();
  return result;
}

format_argument_not_found_error::format_argument_not_found_error(
    const char* message, const format_error_context& context)
    : enhanced_format_error(message, context), context_(context) {}

format_argument_not_found_error::~format_argument_not_found_error() = default;

std::string format_argument_not_found_error::to_string() const {
  std::string result = what();
  result += ": ";
  result += context_.get_context_info();
  return result;
}

FMT_END_NAMESPACE