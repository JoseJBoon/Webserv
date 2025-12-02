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
  ~Parser();

  void  parse(void);
  void  printDetailedAST(void);

private:
  // parsing
  bool            isEndMain(void);
  bool            isBlockDirective(void);
  bool            isStartBlock(void);
  bool            isEndBlock(void);
  bool            isDirective(void);
  bool            isEndDirective(void);
  bool            isParam(void);
  void            next(void);
  bool            accept(TokenKind accept);
  bool            expect(TokenKind expect, std::unordered_set<TokenKind> followSet);
  bool            unexpected(std::unordered_set<TokenKind> followSet);
  void            panic_recovery(std::unordered_set<TokenKind> followSet);
  void            parseParams(Directive& directive);
  void            parseParams(BlockDirective& blockDirective);
  Directive       parseDirective(Identifier context);
  void            parseBlock(BlockDirective& blockDirective);
  BlockDirective  parseBlockDirective(Identifier context);
  void            parseMainContext(void);

  BlockDirective                configs_;
  Lexer&                        lexer_;
  Token                         currentToken_;
  std::unordered_set<TokenKind> followSetMain_{TokenKind::String, TokenKind::Events, TokenKind::Http, TokenKind::Server, TokenKind::Location};
  std::unordered_set<TokenKind> followSetDir_{TokenKind::Semicolon};
  std::unordered_set<TokenKind> followSetBlockDir_{TokenKind::RBrace};

  // printing
  Identifier  kindToIdentifier(TokenKind kind);
  std::string makeSpaces(size_t level);
  std::string identifierToString(Identifier identifier);
  void        printParams(const std::vector<std::string>& params, size_t level);
  void        printDirective(const Directive& directive, size_t level);
  void        printBlockDirective(const BlockDirective& blockDirective, size_t level);
};

#endif
