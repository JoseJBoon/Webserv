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
#include <string>
#include <vector>
#include <cassert>
#include <iostream>


// constructor, destructor
Lexer::Lexer(const std::string& buffer)
  : buffer_(buffer)
  , line_(1)
  , col_(1)
  , posBuffer_(0)
  , idxCurrentToken_(0)
  , madeEofToken_(false)
{

}

// public
void  Lexer::lex()
{
  while (!madeEofToken_)
  {
    makeToken();
  }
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

void  Lexer::printConfigsDebug()
{
  std::cout << "\n##############################\n##### CONFIGS FILE DEBUG #####\n##############################\n\n";
  for (auto token : tokenList_)
  {
    printLexemeTrivia(token);
  }
  std::cout << "\n\n##################################\n##### END CONFIGS FILE DEBUG #####\n##################################\n\n";
}

Token& Lexer::next()
{
  return (tokenList_[++idxCurrentToken_]);
}

Token&  Lexer::current()
{
  return (tokenList_[idxCurrentToken_]);
}

void  Lexer::setTokenErrorTrue()
{
  tokenList_[idxCurrentToken_].error = true;
}


// private
bool  Lexer::is(char c)
{
  return (buffer_[posBuffer_] == c);
}

bool  Lexer::is(std::string_view lexeme)
{
  return (!buffer_.compare(posBuffer_, lexeme.length(), lexeme)
    && isSeparator(buffer_[posBuffer_ + lexeme.length()]));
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

TokenKind  Lexer::detKind()
{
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
    return (TokenKind::Eof);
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
    case TokenKind::Eof:
      return ("\0");
  }
  assert(false && "Invalid TokenKind passed to detLexeme");
  __builtin_unreachable();
}

bool  Lexer::isWhiteSpace(size_t pos)
{
  return (std::isspace(static_cast<unsigned char>(buffer_[pos])));
}

bool  Lexer::isHash(size_t pos)
{
  return ('#' == buffer_[pos]);
}

bool  Lexer::isEndComment(size_t pos)
{
  return (buffer_[pos] == '\n' || buffer_[pos] == '\v' || buffer_[pos] == '\0');
}

std::string  Lexer::extractTrivia()
{
  size_t  start = posBuffer_;
  size_t  end = posBuffer_;
  while (isWhiteSpace(end) || isHash(end))
  {
    while (isWhiteSpace(end))
    {
      ++end;
    }
    if (isHash(end))
    {
      ++end;
      while (!isEndComment(end))
      {
        ++end;
      }
    }
  }
  return (buffer_.substr(start, end - start));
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
    case TokenKind::Eof:
      return ("Eof");
  }
    assert(false && "Invalid Identifier passed to tokenKindToString");
  __builtin_unreachable();
}

void  Lexer::makeToken()
{
  Token token;

  token.leadingTrivia = extractTrivia();
  traverse(token.leadingTrivia);
  token.kind = detKind();
  token.lexeme = detLexeme(token.kind);
  token.line = line_;
  token.col = col_;
  traverse(token.lexeme);
  token.error = false;
  tokenList_.emplace_back(token);
  if (token.kind == TokenKind::Eof)
  {
    madeEofToken_ = true;
  }
}

bool  Lexer::isLineBreak()
{
  return (buffer_[posBuffer_] == '\n' || buffer_[posBuffer_] == '\v');
}

void  Lexer::advance(size_t steps)
{
  for (size_t i = 0; i < steps; ++i)
  {
    if (isLineBreak())
    {
      ++line_;
      col_ = 1;
    }
    else
    {
      ++col_;
    }
    ++posBuffer_;
  }
}

void  Lexer::traverse(const std::string& str)
{
  if (!is('\0'))
  {
    advance(str.length());
  }
}

void  Lexer::printToken(const Token& token)
{
  std::cout << "Token:\n";
  if (token.error == true)
  {
    std::cout << kRed_ << "  ERROR" << kReset_ << "\n";
  }
  std::cout << "  TokenKind: " << tokenKindToString(token.kind) << "\n"
    << "  lexeme:    '" << token.lexeme << "'" << "\n"
    << "  trivia:    '" << token.leadingTrivia << "'" << "\n"
    << "  line:      " << token.line << "\n"
    << "  col:       " << token.col << "\n\n";
}

void  Lexer::printLexemeTrivia(const Token& token)
{
  if (token.error == true)
  {
    std::cout << token.leadingTrivia << kRed_ << token.lexeme << kReset_;
  }
  else
  {
    std::cout << token.leadingTrivia << token.lexeme;
  }
}
