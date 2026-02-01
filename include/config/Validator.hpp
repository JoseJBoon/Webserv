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
#include <array>
#include <set>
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
  bool CheckParamsEmpty(Node& dir, std::string_view message);
  bool CheckNonPrintable(Node& node, std::string_view str);
  void PrintError(std::string_view errorType, std::string_view message, Node& node, bool displayNextToken);
  void Error(std::string_view error_type, std::string_view message, Node& node, bool display_next_token);

  // validation logic
  void ValidateNestedBlocks(Node& node);
  void ValidateNestedDirs(Node& node);
  void ValidateContextBlocks(Node& node);
  void ValidateContextDirs(Node& node);
  void ValidateNumDirs(Node& node);
  void ValidateNumBlocks(Node& node);
  void ValidateBlock(Node& node);
  void ValidateNumHttpAndEvents(Node& main);
  void ValidateIpv4(Node& param, const std::string& ipv4);
  bool ValidateDoubleColon(Node& param, const std::string& ipv6);
  bool ExpandIpv6Left(Node& param, const std::string& ipv6, std::array<std::string, 8>&  quartets, std::size_t& numQuartets);
  bool ExpandIpv6Right(Node& param, const std::string& ipv6, std::array<std::string, 8>& quartets, std::size_t& numQuartets);
  bool ExpandIpv6(Node& param, const std::string& ipv6, std::array<std::string, 8>& quartets);
  void ValidateQuartets(Node& param, std::array<std::string, 8>& quartets);
  void ValidateIpv6(Node& param, const std::string& ipv6);
  void ValidatePortNum(Node& param, const std::string& portNum);
  bool ExtractIpv4(Node& param, std::string& ipv4);
  bool ExtractIpv6(Node& param, std::string& ipv6);
  bool ExtractPortNum(Node& param, std::string& portNum);
  void ValidateListen(Node& node);
  void ValidateName(Node& param);
  void ValidateServer_name(Node& node);
  void ValidateRoot(Node& node);
  void ValidateIndex(Node& node);
  void ValidateTry_files(Node& node);
  void ValidateAlias(Node& node);
  void ValidateClient_max_body_size(Node& node);
  void ValidateClient_body_temp_path(Node& node);
  void ValidateError_page(Node& node);
  void ValidateReturn(Node& node);
  void ValidateSize(Node& param);
  bool IsAllowedMethod(std::string_view lexeme);
  bool IsDuplicate(std::string_view lexeme, std::array<std::size_t, 3>& counts);
  void ValidateAllowed_methods(Node& node);

  bool error_ = false;
  Lexer& lexer_;
  static constexpr std::string_view kRed_ = "\033[31m";
  static constexpr std::string_view kReset_ = "\033[0m";

  std::array<std::string, 3> AllowedMethods_{
    "GET",
    "POST",
    "DELETE"
  };

  std::set<std::string> HttpStatusCodesSet_{
    "400",
    "401",
    "402",
    "404"
  };

  std::string supportedStatusCodesStr_;
  
  std::unordered_map<Identifier, std::unordered_set<Identifier>> valid_dirs_{
    {Identifier::Main, {}},
    {Identifier::Events, {}},
    {Identifier::Http, {Identifier::Index,
                        Identifier::Client_max_body_size,
                        Identifier::Client_body_temp_path,
                        Identifier::Error_page}},
    {Identifier::Server, {Identifier::Listen,
                          Identifier::Server_name,
                          Identifier::Root,
                          Identifier::Index,
                          Identifier::Client_max_body_size,
                          Identifier::Client_body_temp_path,
                          Identifier::Error_page,
                          Identifier::Return}},
    {Identifier::Location, {Identifier::Root,
                            Identifier::Index,
                            Identifier::Alias,
                            Identifier::Client_max_body_size,
                            Identifier::Client_body_temp_path,
                            Identifier::Error_page,
                            Identifier::Return,
                            Identifier::Allowed_methods}}
  };
  
  std::unordered_map<Identifier, std::unordered_set<Identifier>> valid_blocks_{
    {Identifier::Main, {Identifier::Events,
                        Identifier::Http}},
    {Identifier::Events, {}},
    {Identifier::Http, {Identifier::Server}},
    {Identifier::Server, {Identifier::Location}},
    {Identifier::Location, {}}
  };
};

#endif
