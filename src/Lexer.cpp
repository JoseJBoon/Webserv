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

namespace
{
  // helpers for skipWhiteSpaceAndComments
  bool  isWhiteSpace(char c)
  {
    return (std::isspace(static_cast<unsigned char>(c)));
  }

  bool  isNewLine(char c)
  {
    return (c == '\n');
  }

  bool  isHash(char c)
  {
    return (c == '#');
  }

  bool  isNullTerminator(char c)
  {
    return (c == '\0');
  }

  // helpers for makeToken
  bool  isLBrace(char c)
  {
    return (c == '{');
  }

  bool  isRBrace(char c)
  {
    return (c == '}');
  }

  bool  isSemicolon(char c)
  {
    return (c == ';');
  }

  bool  isEnd(char c)
  {
    return (c == '\0');
  }

  bool  isNumber(char c)
  {
    return (std::isdigit(c));
  }

  bool  isSeparator(char c)
  {
    return (isWhiteSpace(c) || isLBrace(c) || isRBrace(c) || isSemicolon(c) || isNullTerminator(c));
  }
}

// constructor, destructor
Lexer::Lexer() : line_(1), col_(1), posBuffer_(0), idxCurrentToken_(0)
{

}

Lexer::~Lexer()
{

}

// public
void  Lexer::lex(const std::string& filename)
{
  readFile(filename);
  while (!isNullTerminator(buffer_[posBuffer_]))
  {
    skipWhitespaceAndComments();
    makeToken();
    traverseLexeme(tokenList_.back().kind, tokenList_.back().lexeme);
  }
  makeToken();
}

void  Lexer::printTokenList()
{
  for (auto token : tokenList_)
  {
    printToken(token);
  }
}

void  Lexer::printToken(const Token& token)
{
  std::cout << "Token:\n" << "  TokenKind: ";
  printTokenKind(token.kind);
  std::cout << "  lexeme:    " << token.lexeme << "\n";
  std::cout << "  line:      " << token.line << "\n";
  std::cout << "  col:       " << token.col << "\n\n"; 
}

void  Lexer::printTokenKind(TokenKind kind)
{
  switch (kind)
  {
    case TokenKind::LBrace:
      std::cout << "LBrace\n";
      break;
    case TokenKind::RBrace:
      std::cout << "RBrace\n";
      break;
    case TokenKind::Semicolon:
      std::cout << "Semicolon\n";
      break;
    case TokenKind::Http:
      std::cout << "Http\n";
      break;
    case TokenKind::Server:
      std::cout << "Server\n";
      break;
    case TokenKind::Location:
      std::cout << "Location\n";
      break;
    case TokenKind::Events:
      std::cout << "Events\n";
      break;
    case TokenKind::String:
      std::cout << "String\n";
      break;
    case TokenKind::Number:
      std::cout << "Number\n";
      break;
    case TokenKind::End:
      std::cout << "End\n";
      break;
  }
}

Token& Lexer::next()
{
  return (tokenList_[++idxCurrentToken_]);
}

Token&  Lexer::current()
{
  return (tokenList_[idxCurrentToken_]);
}

// private
void  Lexer::readFile(const std::string& filename)
{
  std::ifstream file(filename);
  if (!file)
  {
    throw std::runtime_error("Error: cannot open file: " + filename);
  }
  std::ostringstream buffer;
  buffer << file.rdbuf();
  buffer_ = buffer.str();
  if (buffer_.empty())
  {
    throw std::runtime_error("Error: config file empty");
  }
}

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

void  Lexer::skipWhitespaceAndComments()
{
  while (isHash(buffer_[posBuffer_]) || isWhiteSpace(buffer_[posBuffer_]))
  {
    while (isWhiteSpace(buffer_[posBuffer_]))
    {
      advance();
    }
    if (isHash(buffer_[posBuffer_]))
    {
      while (!isNewLine(buffer_[posBuffer_]) && !isNullTerminator(buffer_[posBuffer_]))
      {
        advance();
      }
      if (isNewLine(buffer_[posBuffer_]))
      {
        advance();
      }
    }
  }
}

bool  Lexer::isHttp()
{
  return (!buffer_.compare(posBuffer_, std::strlen("http"), "http")
    && isSeparator(buffer_[posBuffer_ + std::strlen("http")]));
}

bool  Lexer::isServer()
{
  return (!buffer_.compare(posBuffer_, std::strlen("server"), "server")
    && isSeparator(buffer_[posBuffer_ + std::strlen("server")]));
}

bool  Lexer::isLocation()
{
  return (!buffer_.compare(posBuffer_, std::strlen("location"), "location")
    && isSeparator(buffer_[posBuffer_ + std::strlen("location")]));
}

bool  Lexer::isEvents()
{
  return (!buffer_.compare(posBuffer_, std::strlen("events"), "events")
    && isSeparator(buffer_[posBuffer_ + std::strlen("events")]));
}

TokenKind  Lexer::detKind()
{
  if (isLBrace(buffer_[posBuffer_]))
  {
    return (TokenKind::LBrace);
  }
  if (isRBrace(buffer_[posBuffer_]))
  {
    return (TokenKind::RBrace);
  }
  if (isSemicolon(buffer_[posBuffer_]))
  {
    return (TokenKind::Semicolon);
  }
  if (isEnd(buffer_[posBuffer_]))
  {
    return (TokenKind::End);
  }
  if (isNumber(buffer_[posBuffer_]))
  {
    return (TokenKind::Number);
  }
  if (isEvents())
  {
    return (TokenKind::Events);
  }
  if (isHttp())
  {
    return (TokenKind::Http);
  }
  if (isServer())
  {
    return (TokenKind::Server);
  }
  if (isLocation())
  {
    return (TokenKind::Location);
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
    case TokenKind::String:
      return (extractLexeme());
    case TokenKind::Number:
      return (extractLexeme());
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
  tokenList_.push_back(token);
}

void  Lexer::traverseLexeme(TokenKind kind, const std::string& lexeme)
{
  switch (kind)
  {
    case TokenKind::LBrace:
      advance();
      break;
    case TokenKind::RBrace:
      advance();
      break;
    case TokenKind::Semicolon:
      advance();
      break;
    case TokenKind::Http:
      advance(std::strlen("http"));
      break;
    case TokenKind::Server:
      advance(std::strlen("server"));
      break;
    case TokenKind::Location:
      advance(std::strlen("location"));
      break;
    case TokenKind::Events:
      advance(std::strlen("events"));
      break;
    case TokenKind::String:
      advance(lexeme.length());
      break;
    case TokenKind::Number:
      advance(lexeme.length());
      break;
    case TokenKind::End:
      break;
  }
}
