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
# include <unordered_set>
# include <cassert>

enum class  Identifier
{
  Main,
  Directive,
  Events,
  Http,
  Server,
  Location,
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
  ~Parser();

  void  parse(void);
  void  printDetailedAST(void);
  void  printConfigTree(void);
  void  printConfigsDebug(void);

private:
  // helper functions
  bool            isEnd(void);
  bool            isBlockDirective(void);
  bool            isStartBlock(void);
  bool            isEndBlock(void);
  bool            isDirective(void);
  bool            isEndDirective(void);
  bool            isParam(void);
  Identifier      kindToIdentifier(TokenKind kind);
  bool            isTrivia(void);
  void            next(void);
  void            nextNonTrivia(void);
  std::string     buildExpMessage(TokenKind expect);
  void            printError(std::string_view expectedMessage);

  // accept-expect-unexpected idiom
  bool            accept(TokenKind accept);
  bool            expect(TokenKind expect);
  bool            unexpected(std::string_view);

  // parsing logic
  Directive       parseDirective(Identifier context);
  void            parseBlock(BlockDirective& blockDirective);
  BlockDirective  parseBlockDirective(Identifier context);
  void            parseMainContext(void);

  // printAST
  std::string makeSpaces(size_t level);
  std::string identifierToString(Identifier identifier);
  void        printParams(const std::vector<std::string>& params, size_t level);
  void        printDirective(const Directive& directive, size_t level);
  void        printBlockDirective(const BlockDirective& blockDirective, size_t level);

  // build config tree string
  void  appendError(void);
  void  appendCorrect(void);
  void  appendIndentation(int level);
  void  appendSpace(void);
  void  appendNL(void);
  void  buildDirectiveString(int level);
  void  buildBlockDirectiveString(int level);
  void  buildConfigTreeString(void);

  BlockDirective    configs_;
  Lexer&            lexer_;
  Token             currentToken_;
  const std::string red_ = "\033[31m";
  const std::string reset_ = "\033[0m";
  std::string       configTree_;

};

#endif
