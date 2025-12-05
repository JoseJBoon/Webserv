/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Lexer.hpp                                           :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/02 10:35:18 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/02 10:35:23 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */

#ifndef LEXER_HPP
# define LEXER_HPP

# include <fstream>
# include <string>
# include <cstring>
# include <sstream>
# include <cctype>
# include <vector>

# include <iostream>
# include <cassert>

enum class TokenKind
{
  LBrace,
  RBrace,
  Semicolon,
  Events,
  Http,
  Location,
  Server,
  String,
  Number,
  End
};

struct Token
{
  TokenKind   kind;
  std::string lexeme;
  std::string trivia;
  size_t      line;
  size_t      col;
  bool        error;
};

class Lexer
{
  public:
    Lexer(const std::string& buffer);
    Lexer(const Lexer& other) = delete;
    Lexer(Lexer&& other) noexcept = delete;
    Lexer& operator=(const Lexer& other) = delete;
    Lexer& operator=(Lexer&& other) noexcept = delete;
    ~Lexer(void);

    void        lex(void);
    void        printTokenList(void);
    Token&      next(void);
    Token&      current(void);
    void        resetIdxCurrentToken(void);
    void        setTokenErrorTrue(void);

  private:
    void        advance(size_t steps = 1);
    bool        is(char c);
    bool        is(std::string_view);
    bool        isSeparator(char c);
    TokenKind   detKind(void);
    std::string extractLexeme(void);
    std::string extractHorizontalWhiteSpace(void);
    std::string extractVerticalWhiteSpace(void);
    std::string extractComment(void);
    std::string detLexeme(TokenKind kind);
    std::string extractTrivia(void);
    std::string tokenKindToString(TokenKind kind);
    void        makeToken(void);
    void        traverse(TokenKind kind, const std::string& lexeme);
    void        printToken(const Token& token);
    void        printWarning(void);

    std::string         buffer_;
    std::vector<Token>  tokenList_;
    size_t              line_;
    size_t              col_;
    size_t              posBuffer_;
    size_t              idxCurrentToken_;
    const std::string   red_ = "\033[31m";
    const std::string   reset_ = "\033[0m";
};

#endif
