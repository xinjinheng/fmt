// Formatting library for C++
//
// Copyright (c) 2012 - present, Victor Zverovich
// All rights reserved.
//
// For the license information refer to format.h.

#ifndef FMT_ERROR_H_  // NOLINT(build/header_guard)
#define FMT_ERROR_H_

#include <cstdint>
#include <memory>
#include <string>
#include <typeinfo>
#include <vector>

#include "format.h"

FMT_BEGIN_NAMESPACE

// Macro to enable enhanced error handling features
#ifndef FMT_ENABLE_ENHANCED_ERRORS
#  define FMT_ENABLE_ENHANCED_ERRORS 0
#endif

// Forward declarations
class format_error_context;
class format_error_info;

// Base class for all format errors with enhanced information
class FMT_API enhanced_format_error : public format_error {
 public:
  // Constructor with basic error message
  explicit enhanced_format_error(const char* message);
  
  // Constructor with error context
  enhanced_format_error(const char* message, const format_error_context& context);
  
  // Virtual destructor for proper polymorphism
  ~enhanced_format_error() override;
  
  // Get error context information
  virtual const format_error_context* get_context() const { return nullptr; }
  
  // Serialize error to string with full context
  virtual std::string to_string() const;
};

// Error context containing detailed information about the error
class FMT_API format_error_context {
 public:
  // Error types
  enum class error_type {
    unknown,
    invalid_type,
    out_of_memory,
    invalid_specifier,
    argument_not_found,
    duplicate_argument,
    invalid_format_string,
    buffer_overflow,
    unsupported_feature
  };
  
  // Default constructor
  format_error_context() = default;
  
  // Constructor with error type
  explicit format_error_context(error_type type) : error_type_(type) {}
  
  // Setters for context information
  void set_format_string(const char* fmt, std::size_t pos) {
    format_string_ = fmt;
    error_position_ = pos;
  }
  
  void set_argument_info(std::size_t index, const char* type_name) {
    arg_index_ = index;
    arg_type_ = type_name;
  }
  
  void set_expected_type(const char* type_name) {
    expected_type_ = type_name;
  }
  
  void set_error_code(int code) { error_code_ = code; }
  
  // Getters for context information
  error_type get_error_type() const { return error_type_; }
  const char* get_format_string() const { return format_string_; }
  std::size_t get_error_position() const { return error_position_; }
  std::size_t get_argument_index() const { return arg_index_; }
  const char* get_argument_type() const { return arg_type_; }
  const char* get_expected_type() const { return expected_type_; }
  int get_error_code() const { return error_code_; }
  
  // Get formatted context information
  std::string get_context_info() const;
  
 private:
  error_type error_type_ = error_type::unknown;
  const char* format_string_ = nullptr;
  std::size_t error_position_ = 0;
  std::size_t arg_index_ = static_cast<std::size_t>(-1);
  const char* arg_type_ = nullptr;
  const char* expected_type_ = nullptr;
  int error_code_ = 0;
};

// Specialized exception types

class FMT_API format_invalid_type_error : public enhanced_format_error {
 public:
  format_invalid_type_error(const char* message, const format_error_context& context);
  ~format_invalid_type_error() override;
  
  const format_error_context* get_context() const override { return &context_; }
  std::string to_string() const override;
  
 private:
  format_error_context context_;
};

class FMT_API format_out_of_memory_error : public enhanced_format_error {
 public:
  format_out_of_memory_error(const char* message, const format_error_context& context);
  ~format_out_of_memory_error() override;
  
  const format_error_context* get_context() const override { return &context_; }
  std::string to_string() const override;
  
 private:
  format_error_context context_;
};

class FMT_API format_invalid_specifier_error : public enhanced_format_error {
 public:
  format_invalid_specifier_error(const char* message, const format_error_context& context);
  ~format_invalid_specifier_error() override;
  
  const format_error_context* get_context() const override { return &context_; }
  std::string to_string() const override;
  
 private:
  format_error_context context_;
};

class FMT_API format_argument_not_found_error : public enhanced_format_error {
 public:
  format_argument_not_found_error(const char* message, const format_error_context& context);
  ~format_argument_not_found_error() override;
  
  const format_error_context* get_context() const override { return &context_; }
  std::string to_string() const override;
  
 private:
  format_error_context context_;
};

// Error recovery options
struct error_recovery_options {
  // Strategy for handling errors
  enum class strategy {
    abort,              // Abort on first error (default behavior)
    skip,               // Skip invalid arguments
    replace,            // Replace with error message
    custom              // Use custom handler
  };
  
  strategy recovery_strategy = strategy::abort;
  
  // Replacement string for replace strategy
  std::string replacement_pattern = "<fmt-error: {}>";
  
  // Maximum number of errors to recover from
  std::size_t max_errors = 10;
  
  // Callback for custom error handling
  using error_handler = std::function<void(const enhanced_format_error&)>;
  error_handler handler = nullptr;
};

// Error recovery context for format_try functions
class error_recovery_context {
 public:
  explicit error_recovery_context(const error_recovery_options& options)
      : options_(options), error_count_(0) {}
  
  // Check if we can recover from an error
  bool can_recover() const {
    return options_.recovery_strategy != error_recovery_options::strategy::abort &&
           error_count_ < options_.max_errors;
  }
  
  // Handle an error and return replacement text if needed
  std::string handle_error(const enhanced_format_error& error) {
    ++error_count_;
    
    if (options_.handler) {
      options_.handler(error);
    }
    
    switch (options_.recovery_strategy) {
      case error_recovery_options::strategy::replace:
        return fmt::format(options_.replacement_pattern, error.what());
      case error_recovery_options::strategy::skip:
        return "";
      default:
        return "";
    }
  }
  
  std::size_t get_error_count() const { return error_count_; }
  
 private:
  error_recovery_options options_;
  std::size_t error_count_;
};

// Helper functions for error context creation

FMT_INLINE format_error_context create_invalid_type_context(
    const char* fmt, std::size_t pos, std::size_t arg_index, 
    const char* actual_type, const char* expected_type) {
  format_error_context ctx(format_error_context::error_type::invalid_type);
  ctx.set_format_string(fmt, pos);
  ctx.set_argument_info(arg_index, actual_type);
  ctx.set_expected_type(expected_type);
  return ctx;
}

FMT_INLINE format_error_context create_out_of_memory_context(
    const char* fmt, std::size_t pos, int error_code = 0) {
  format_error_context ctx(format_error_context::error_type::out_of_memory);
  ctx.set_format_string(fmt, pos);
  ctx.set_error_code(error_code);
  return ctx;
}

FMT_INLINE format_error_context create_invalid_specifier_context(
    const char* fmt, std::size_t pos, std::size_t arg_index = static_cast<std::size_t>(-1)) {
  format_error_context ctx(format_error_context::error_type::invalid_specifier);
  ctx.set_format_string(fmt, pos);
  if (arg_index != static_cast<std::size_t>(-1)) {
    ctx.set_argument_info(arg_index, "");
  }
  return ctx;
}

// Enhanced format functions with error recovery

#if FMT_ENABLE_ENHANCED_ERRORS

// Format with error recovery
FMT_API std::string format_try(const error_recovery_options& options,
                               format_string<> fmt, auto&&... args) {
  // Implementation will be provided in error-inl.h
  return "";
}

// Format to with error recovery
FMT_API void format_to_try(memory_buffer& buf, 
                           const error_recovery_options& options,
                           format_string<> fmt, auto&&... args) {
  // Implementation will be provided in error-inl.h
}

#endif  // FMT_ENABLE_ENHANCED_ERRORS

FMT_END_NAMESPACE

#endif  // FMT_ERROR_H_