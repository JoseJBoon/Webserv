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
  size_t      line;
  size_t      col;
};

class Lexer
{
  public:
    Lexer(void);
    Lexer(const Lexer& other) = delete;
    Lexer(Lexer&& other) noexcept = delete;
    Lexer& operator=(const Lexer& other) = delete;
    Lexer& operator=(Lexer&& other) noexcept = delete;
    ~Lexer(void);

    void    lex(const std::string& filename);
    void    printTokenList(void);
    void    printToken(const Token& token);
    void    printTokenKind(TokenKind kind);
    Token&  next(void);
    Token&  current(void);

  private:
    void        readFile(const std::string& filename);
    void        advance(size_t steps = 1);
    void        skipWhitespaceAndComments(void);
    bool        isHttp(void);
    bool        isServer(void);
    bool        isLocation(void);
    bool        isEvents(void);
    TokenKind   detKind(void);
    std::string extractLexeme(void);
    std::string detLexeme(TokenKind kind);
    void        makeToken(void);
    void        traverseLexeme(TokenKind kind, const std::string& lexeme);

    std::string         buffer_;
    std::vector<Token>  tokenList_;
    size_t              line_;
    size_t              col_;
    size_t              posBuffer_;
    size_t              idxCurrentToken_;
};

#endif
