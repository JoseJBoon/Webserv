/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Lexer.cpp                                           :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/02 10:36:50 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/02 10:36:51 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */


#include "../include/Lexer.hpp"

// constructor, destructor
Lexer::Lexer(const std::string& buffer)
  : buffer_(buffer)
  , line_(1)
  , col_(1)
  , posBuffer_(0)
  , idxCurrentToken_(0)
{

}

Lexer::~Lexer()
{

}

// public
void  Lexer::lex()
{
  while (buffer_[posBuffer_] != '\0')
  {
    makeToken();
    traverseLexeme(tokenList_.back().kind, tokenList_.back().lexeme);
  }
  makeToken();
}

void  Lexer::printTokenList()
{
  std::cout << "\n#####################\n##### TOKENLIST #####\n#####################\n\n";
  for (auto token : tokenList_)
  {
    printToken(token);
  }
  std::cout << "#########################\n##### END TOKENLIST #####\n#########################\n\n";
}

void  Lexer::printToken(const Token& token)
{
  std::cout << "Token:\n";
  if (token.error == true)
  {
    std::cout << red_ << "  ERROR" << reset_ << "\n";
  }
  std::cout << "  TokenKind: " << tokenKindToString(token.kind) << "\n"
    << "  lexeme:    '" << token.lexeme << "'" << "\n"
    << "  line:      " << token.line << "\n"
    << "  col:       " << token.col << "\n\n";
}

std::string  Lexer::tokenKindToString(TokenKind kind)
{
  switch (kind)
  {
    case TokenKind::LBrace:
      return ("LBrace");
    case TokenKind::RBrace:
      return ("RBrace");
    case TokenKind::Semicolon:
      return ("Semicolon");
    case TokenKind::Http:
      return ("Http");
    case TokenKind::Server:
      return ("Server");
    case TokenKind::Location:
      return ("Location");
    case TokenKind::Events:
      return ("Events");
    case TokenKind::String:
      return ("String");
    case TokenKind::Number:
      return ("Number");
    case TokenKind::End:
      return ("End");
    case TokenKind::Comment:
      return ("Comment");
    case TokenKind::HorizontalWhiteSpace:
      return ("HorizontalWhiteSpace");
    case TokenKind::VerticalWhiteSpace:
      return ("VerticalWhiteSpace");
  }
    assert(false && "Invalid Identifier passed to tokenKindToString");
  __builtin_unreachable();
}

Token& Lexer::next()
{
  return (tokenList_[++idxCurrentToken_]);
}

Token&  Lexer::current()
{
  return (tokenList_[idxCurrentToken_]);
}

void  Lexer::resetIdxCurrentToken()
{
  idxCurrentToken_ = 0;
}

void  Lexer::setTokenErrorTrue()
{
  tokenList_[idxCurrentToken_].error = true;
}

// private
void  Lexer::advance(size_t steps)
{
  for (size_t i = 0; i < steps; ++i)
  {
    if (buffer_[posBuffer_] == '\n')
    {
      line_++;
      col_ = 1;
    }
    else
    {
      col_++;
    }
    posBuffer_++;
  }
}

bool  Lexer::isSeparator(char c)
{
  return (std::isspace(static_cast<unsigned char>(c))
    || c == '{'
    || c == '}'
    || c == ';'
    || c == '#'
    || c == '\0');
}

bool  Lexer::is(char c)
{
  return (buffer_[posBuffer_] == c);
}

bool  Lexer::is(std::string_view lexeme)
{
  return (!buffer_.compare(posBuffer_, lexeme.length(), lexeme)
    && isSeparator(buffer_[posBuffer_ + lexeme.length()]));
}

TokenKind  Lexer::detKind()
{
  if (is(' ') || is('\t') || is('\f') || is('\r'))
  {
    return (TokenKind::HorizontalWhiteSpace);
  }
  if (is('{'))
  {
    return (TokenKind::LBrace);
  }
  if (is('}'))
  {
    return (TokenKind::RBrace);
  }
  if (is(';'))
  {
    return (TokenKind::Semicolon);
  }
  if (is('\0'))
  {
    return (TokenKind::End);
  }
  if (is('\n') || is('\v'))
  {
    return (TokenKind::VerticalWhiteSpace);
  }
  if (std::isdigit(buffer_[posBuffer_]))
  {
    return (TokenKind::Number);
  }
  if (is("events"))
  {
    return (TokenKind::Events);
  }
  if (is("http"))
  {
    return (TokenKind::Http);
  }
  if (is("server"))
  {
    return (TokenKind::Server);
  }
  if (is("location"))
  {
    return (TokenKind::Location);
  }
  if (is('#'))
  {
    return (TokenKind::Comment);
  }
  return (TokenKind::String);
}

std::string Lexer::extractLexeme()
{
  size_t  start = posBuffer_;
  size_t  end = posBuffer_;
  while (!isSeparator(buffer_[end]))
  {
    ++end;
  }
  return (buffer_.substr(start, end - start));
}

std::string Lexer::extractHorizontalWhiteSpace()
{
  size_t  start = posBuffer_;
  size_t  end = posBuffer_;
  while (buffer_[end] == ' ' || buffer_[end] == '\t' || buffer_[end] == '\f' || buffer_[end] == '\r')
  {
    ++end;
  }
  return (buffer_.substr(start, end - start));
}

std::string Lexer::extractComment()
{
  size_t  start = posBuffer_;
  size_t  end = posBuffer_;
  while (buffer_[end] != '\n')
  {
    ++end;
  }
  return (buffer_.substr(start, end - start));
}

std::string Lexer::extractVerticalWhiteSpace()
{
  size_t  start = posBuffer_;
  size_t  end = posBuffer_;
  while (buffer_[end] == '\n' || buffer_[end] == '\v')
  {
    ++end;
  }
  return (buffer_.substr(start, end - start));
}

std::string  Lexer::detLexeme(TokenKind kind)
{
  switch (kind)
  {
    case TokenKind::LBrace:
      return ("{");
    case TokenKind::RBrace:
      return ("}");
    case TokenKind::Semicolon:
      return (";");
    case TokenKind::Events:
      return ("events");
    case TokenKind::Http:
      return ("http");
    case TokenKind::Location:
      return ("location");
    case TokenKind::Server:
      return ("server");
    case TokenKind::VerticalWhiteSpace:
      return (extractVerticalWhiteSpace());
    case TokenKind::String:
      return (extractLexeme());
    case TokenKind::Number:
      return (extractLexeme());
    case TokenKind::HorizontalWhiteSpace:
      return (extractHorizontalWhiteSpace());
    case TokenKind::Comment:
      return (extractComment());
    case TokenKind::End:
      return ("\0");
  }
  assert(false && "Invalid TokenKind passed to detLexeme");
  __builtin_unreachable();
}

void  Lexer::makeToken()
{
  Token token;

  token.kind = detKind();
  token.lexeme = detLexeme(token.kind);
  token.line = line_;
  token.col = col_;
  token.error = false;
  tokenList_.push_back(token);
}

void  Lexer::traverseLexeme(TokenKind kind, const std::string& lexeme)
{
  if (kind != TokenKind::End)
  {
    advance(lexeme.length());
  }
}
