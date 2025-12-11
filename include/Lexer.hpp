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

# include <vector>
# include <string>
# include <iostream>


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
  Eof
};

struct Token
{
  TokenKind   kind;
  std::string lexeme;
  std::string leadingTrivia;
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
    ~Lexer() = default;

    void        lex(void);
    void        printTokenList(void);
    void        printConfigsDebug(void);
    Token&      next(void);
    Token&      current(void);
    void        setTokenErrorTrue(void);

  private:
    bool        is(char c);
    bool        is(std::string_view);
    bool        isSeparator(char c);
    TokenKind   detKind(void);
    std::string extractLexeme(void);
    std::string detLexeme(TokenKind kind);
    bool        isWhiteSpace(size_t pos);
    bool        isHash(size_t pos);
    bool        isEndComment(size_t pos);
    std::string extractTrivia(void);
    std::string tokenKindToString(TokenKind kind);
    void        makeToken(void);
    bool        isLineBreak(void);
    void        advance(size_t steps = 1);
    void        traverse(const std::string& lexeme);
    void        printToken(const Token& token);
    void        printLexemeTrivia(const Token& token);

    std::string         buffer_;
    std::vector<Token>  tokenList_;
    size_t              line_;
    size_t              col_;
    size_t              posBuffer_;
    size_t              idxCurrentToken_;
    bool                madeEofToken_;
    static constexpr std::string_view   kRed_ = "\033[31m";
    static constexpr std::string_view   kReset_ = "\033[0m";
};

#endif
