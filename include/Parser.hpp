/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Parser.hpp                                          :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/02 10:35:32 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/02 10:35:34 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */


#ifndef PARSER_HPP
# define PARSER_HPP

# include "Lexer.hpp"

# include <vector>
# include <iostream>
# include <string>

enum class  Identifier
{
  Main,
  Directive,
  Events,
  Http,
  Server,
  Location
};

struct  Directive
{
  std::string               name;
  Identifier                context;
  std::vector<std::string>  params;
  bool                      error;
};

struct  BlockDirective
{
  Identifier                   name;
  Identifier                   context;
  std::vector<std::string>     params;
  std::vector<Directive>       directives;
  std::vector<BlockDirective>  nestedBlocks;
  bool                         error;
};

class Parser
{
public:
  Parser(Lexer& lexer);
  Parser(const Parser& other) = delete;
  Parser(Parser&& other) noexcept = delete;
  Parser& operator=(const Parser& other) = delete;
  Parser& operator=(Parser&& other) noexcept = delete;
  ~Parser() = default;

  void  parse(void);
  void  printDetailedAST(void);

private:
  // helper functions
  bool            isEof(void);
  bool            isBlockDirective(void);
  bool            isHttp(void);
  bool            isEvents(void);
  bool            isServer(void);
  bool            isLocation(void);
  bool            isLBrace(void);
  bool            isRBrace(void);
  bool            isDirective(void);
  bool            isSemicolon(void);
  bool            isParam(void);
  Identifier      kindToIdentifier(TokenKind kind);
  void            next(void);
  void            printError(std::string_view errorType, std::string_view expectedMessage = "");
  void            error(std::string_view error_type, std::string_view message, bool skip);
  void            context_error(BlockDirective& blockDirective);
  void            validate_context(BlockDirective& blockDirective);
  void            validate_num_events_http(BlockDirective& blockDirective);

  // parsing logic
  Directive       parseDirective(Identifier context);
  void            parseLBrace(BlockDirective& blockDirective);
  void            parseRBrace(BlockDirective& blockDirective);
  void            parseBlock(BlockDirective& blockDirective);
  void            parseLocationParam(BlockDirective& blockDirective);
  BlockDirective  parseBlockDirective(Identifier context);

  // printAST
  std::string makeSpaces(size_t level);
  std::string identifierToString(Identifier identifier);
  void        printParams(const std::vector<std::string>& params, size_t level);
  void        printDirective(const Directive& directive, size_t level);
  void        printBlockDirective(const BlockDirective& blockDirective, size_t level);

  BlockDirective    configs_;
  Lexer&            lexer_;
  Token             currentToken_;
  static constexpr std::string_view kRed_ = "\033[31m";
  static constexpr std::string_view kReset_ = "\033[0m";
  int               num_events_;
  int               num_http_;
};

#endif
