/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Validator.hpp                                       :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/17 15:27:41 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/17 15:27:43 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */


#ifndef VALIDATOR_HPP
#define VALIDATOR_HPP

#include "Lexer.hpp"
#include "Parser.hpp"
#include <vector>
#include <unordered_map>
#include <unordered_set>

class Validator
{
public:
  Validator(Lexer& lexer);
  Validator(const Validator& other) = delete;
  Validator(Validator&& other) = delete;
  Validator& operator=(const Validator& other) = delete;
  Validator& operator=(Validator&& other) = delete;
  ~Validator() = default;

  bool ValidateAst(Node& ast);

private:
  // helper functions
  std::string IdentifierToString(Identifier identifier);
  void PrintError(std::string_view errorType, std::string_view message, Node& node);
  void Error(std::string_view error_type, std::string_view message, Node& node);

  // validation logic
  void ValidateNumHttpAndEvents(Node& main);
  void ValidateMain(Node& node);
  void ValidateEvents(Node& node);
  void ValidateHttp(Node& node);
  void ValidateServer(Node& node);
  void ValidateLocation(Node& node);
  void ValidateListen(Node& node);
  void ValidateServer_name(Node& node);
  void ValidateRoot(Node& node);
  void ValidateTry_files(Node& node);
  void ValidateAlias(Node& node);
  void ValidateClient_max_body_size(Node& node);
  void ValidateError_page(Node& node);
  void ValidateAllowed_methods(Node& node);

  bool error_ = false;
  Lexer& lexer_;
  static constexpr std::string_view kRed_ = "\033[31m";
  static constexpr std::string_view kReset_ = "\033[0m";
  std::unordered_map<Identifier, std::unordered_set<Identifier>> valid_dirs_;
};

#endif
