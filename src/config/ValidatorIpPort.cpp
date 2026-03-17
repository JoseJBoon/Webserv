/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   ValidatorIpPort.cpp                                 :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2026/03/17 11:49:00 by jstuhrin       #+#    #+#                */
/*   Updated: 2026/03/17 11:49:10 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */

#include <optional>
#include <charconv>
#include <array>
#include <sstream>

#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/ValidatorIpPort.hpp"

ValidatorIpPort::ValidatorIpPort(Lexer& lexer)
  : lexer_(lexer)
  , error_(false)
{}

std::optional<std::string> ValidatorIpPort::GetNormalizedIpv6(const std::string& ipv6) const
{
  if (normalizedIpv6Adresses_.count(ipv6) != 0)
  {
    return normalizedIpv6Adresses_.at(ipv6);
  }
  return {};
}

std::string ValidatorIpPort::BuildErrorMessage(std::string_view errorType, std::string_view message, std::size_t idx)
{
  std::stringstream ss;

  std::size_t line = lexer_.GetLine(idx);
  std::size_t col = lexer_.GetCol(idx);
  std::string_view lexeme = lexer_.GetLexeme(idx);

  ss << line << ":" << col << ": " << kRed_ << "error:" << kReset_ << " " << errorType << ": " << "`" << kRed_ << lexeme
    << kReset_ << "`" << message << "\n";
  return ss.str();
}

void ValidatorIpPort::Error(std::string_view error_type, std::string_view message, Node& node, std::size_t idx)
{
  lexer_.SetTokenErrorMessage(idx, BuildErrorMessage(error_type, message, idx));
  lexer_.SetTokenErrorTrue(idx);
  node.error = true;
  error_ = true;
}

void ValidatorIpPort::ValidateIpv4(Node& param, const std::string& ipv4)
{
  std::vector<std::string> octetts;
  std::string::size_type start = 0;
  std::string::size_type end = ipv4.find('.');
  while (end != std::string::npos)
  {
    octetts.emplace_back(ipv4.substr(start, end - start));
    start = end + 1;
    end = ipv4.find('.', start);
  }
  octetts.emplace_back(ipv4.substr(start));
  if (octetts.size() != 4)
  {
    Error("ipv4 address must have four octetts", "", param, param.idxTokenListStart);
    return;
  }
  for (const std::string& octett : octetts)
  {
    if (octett.empty())
    {
      Error("empty octett in ipv4 address", "", param, param.idxTokenListStart);
      return;
    }
    if (octett[0] == '0' && std::isdigit(static_cast<unsigned char>(octett[1])))
    {
      Error("leading zero", "", param, param.idxTokenListStart);
      return;
    }
    std::size_t octettNum{};
    auto [ptr, ec] = std::from_chars(octett.data(), octett.data() + octett.size(), octettNum);
    if (ptr != octett.data() + octett.size())
    {
      Error("illegal character", "", param, param.idxTokenListStart);
      return;
    }
    if (ec == std::errc::result_out_of_range)
    {
      Error("overflow", "", param, param.idxTokenListStart);
      return;
    }
    if (octettNum > 255)
    {
      Error("number too large", "", param, param.idxTokenListStart);
      return;
    }
  }
}

bool ValidatorIpPort::ValidateDoubleColon(Node& param, const std::string& ipv6)
{
  std::string::size_type posDoubleColon = ipv6.find("::");
  if (posDoubleColon == std::string::npos)
  {
    return true;
  }
  posDoubleColon = ipv6.find("::", posDoubleColon + 1);
  if (posDoubleColon == std::string::npos)
  {
    return true;
  }
  Error("unexpected `::`", "", param, param.idxTokenListStart);
  return false;
}

bool ValidatorIpPort::ExpandIpv6Left(Node& param, const std::string& ipv6, std::array<std::string, 8>& quartets,
                               std::size_t& numQuartets, bool hasZeroCompression)
{
  std::string::size_type start = 0;
  std::string::size_type end = ipv6.find("::");
  if (end == std::string::npos)
  {
    end = ipv6.size();
  }
  std::string ipv6Left = ipv6.substr(start, end - start);
  if (ipv6Left.empty())
  {
    return true;
  }
  if (ipv6Left.front() == ':' || ipv6Left.back() == ':')
  {
    Error("empty quartet in ipv6 address", "", param, param.idxTokenListStart);
    return false;
  }
  end = ipv6Left.find(':');
  std::size_t i = 0;
  while (true)
  {
    if (end == std::string::npos)
    {
      end = ipv6Left.size();
    }
    ++numQuartets;
    if (numQuartets > 8 || (hasZeroCompression && numQuartets > 7))
    {
      Error("too many quartets in ipv6 address", "", param, param.idxTokenListStart);
      return false;
    }
    quartets[i] = ipv6Left.substr(start, end - start);
    ++i;
    if (end == ipv6Left.size())
    {
      break;
    }
    start = end + 1;
    end = ipv6Left.find(':', start);
  }
  return true;
}

bool ValidatorIpPort::ExpandIpv6Right(Node& param, const std::string& ipv6, std::array<std::string, 8>& quartets,
                                std::size_t& numQuartets, bool hasZeroCompression)
{
  if (ipv6.find("::") == std::string::npos)
  {
    return true;
  }
  std::string::size_type start = ipv6.find("::") + 2;
  std::string::size_type end = ipv6.size();
  std::string ipv6Right = ipv6.substr(start, end - start);
  if (ipv6Right.empty())
  {
    return true;
  }
  if (ipv6Right.front() == ':' || ipv6Right.back() == ':')
  {
    Error("empty quartet in ipv6 address", "", param, param.idxTokenListStart);
    return false;
  }
  std::string::size_type colon = ipv6Right.find_last_of(':');
  start = colon + 1;
  end = ipv6Right.size();
  std::size_t i = 7;
  while (true)
  {
    if (colon == std::string::npos)
    {
      start = 0;
    }
    ++numQuartets;
    if (numQuartets > 8 || (hasZeroCompression && numQuartets > 7))
    {
      Error("too many quartets in ipv6 address", "", param, param.idxTokenListStart);
      return false;
    }
    quartets[i] = ipv6Right.substr(start, end - start);
    --i;
    if (start == 0)
    {
      break;
    }
    end = colon;
    colon = ipv6Right.find_last_of(':', colon - 1);
    start = colon + 1;
  }
  return true;
}

bool ValidatorIpPort::ExpandIpv6(Node& param, const std::string& ipv6, std::array<std::string, 8>& quartets)
{
  std::string::size_type end = ipv6.find(':');
  if (end == std::string::npos)
  {
    Error("invalid ipv6 address", "", param, param.idxTokenListStart);
    return false;
  }
  std::size_t numQuartets = 0;
  bool hasZeroCompression = ipv6.find("::") == std::string::npos ? false : true;
  if (!ExpandIpv6Left(param, ipv6, quartets, numQuartets, hasZeroCompression) ||
      !ExpandIpv6Right(param, ipv6, quartets, numQuartets, hasZeroCompression))
  {
    return false;
  }
  if (!hasZeroCompression && numQuartets < 8)
  {
    Error("too few quartets in ipv6 address", "", param, param.idxTokenListStart);
    return false;
  }
  return true;
}

void ValidatorIpPort::ValidateQuartets(Node& param, std::array<std::string, 8>& quartets)
{
  for (const std::string& q : quartets)
  {
    if (q.size() > 4)
    {
      Error("ipv6 quartet too long", "", param, param.idxTokenListStart);
      return;
    }
    for (const char c : q)
    {
      if (!std::isxdigit(static_cast<unsigned char>(c)))
      {
        Error("illegal character in ipv6 quartet", "", param, param.idxTokenListStart);
        return;
      }
    }
  }
}

void ValidatorIpPort::NormalizeIpv6(std::array<std::string, 8>& quartets, const std::string& ipv6, std::string& normalizedIpv6)
{
  for (std::size_t i = 0; i < quartets.size(); ++i)
  {
    if (i > 0)
    {
      normalizedIpv6.append(":");
    }
    normalizedIpv6.append(quartets[i]);
  }
  normalizedIpv6Adresses_.emplace(ipv6, normalizedIpv6);
}

void ValidatorIpPort::ValidateIpv6(Node& param, const std::string& ipv6, std::string& normalizedIpv6)
{
  if (ipv6.empty())
  {
    Error("empty ipv6 address", "", param, param.idxTokenListStart);
    return;
  }
  if (!ValidateDoubleColon(param, ipv6))
  {
    return;
  }
  std::array<std::string, 8> quartets;
  for (std::string& q : quartets)
  {
    q = "0";
  }
  if (!ExpandIpv6(param, ipv6, quartets))
  {
    return;
  }
  ValidateQuartets(param, quartets);
  NormalizeIpv6(quartets, ipv6, normalizedIpv6);
}

void ValidatorIpPort::ValidatePortNum(Node& param, const std::string& portNum)
{
  if (portNum.size() > 1 && portNum[0] == '0')
  {
    Error("leading zero", "", param, param.idxTokenListStart);
    return;
  }
  std::size_t num{};
  auto [ptr, ec] = std::from_chars(portNum.data(), portNum.data() + portNum.size(), num);
  if (ptr != portNum.data() + portNum.size())
  {
    Error("illegal character", "", param, param.idxTokenListStart);
    return;
  }
  if (ec == std::errc::result_out_of_range)
  {
    Error("overflow", "", param, param.idxTokenListStart);
    return;
  }
  if (num > 65535)
  {
    Error("port number out of range", "", param, param.idxTokenListStart);
  }
}

bool ValidatorIpPort::ExtractIpv4(Node& param, std::string& ipv4)
{
  if (param.lexeme.front() == '[' || param.lexeme.find('.') == std::string::npos)
  {
    return false;
  }
  std::string::size_type end = param.lexeme.find(':');
  if (end == std::string::npos)
  {
    ipv4 = param.lexeme;
    return true;
  }
  ipv4 = param.lexeme.substr(0, end);
  return true;
}

bool ValidatorIpPort::ExtractIpv6(Node& param, std::string& ipv6)
{
  if (param.lexeme.front() != '[')
  {
    return false;
  }
  std::string::size_type end = param.lexeme.find(']');
  if (end == std::string::npos)
  {
    Error("missing `]`", "", param, param.idxTokenListStart);
    return false;
  }
  ipv6 = param.lexeme.substr(1, end - 1);
  return true;
}

bool ValidatorIpPort::ExtractPortNum(Node& param, std::string& portNum)
{
  if (param.lexeme.front() == '[')
  {
    std::string::size_type posRBrace = param.lexeme.find(']');
    if (posRBrace == std::string::npos)
    {
      return false;
    }
    if (posRBrace + 1 != param.lexeme.size() && param.lexeme[posRBrace + 1] != ':')
    {
      Error("illegal character", "", param, param.idxTokenListStart);
    }
    std::string::size_type start = param.lexeme.find(':', posRBrace);
    if (start == std::string::npos)
    {
      return false;
    }
    portNum = param.lexeme.substr(start + 1);
    return true;
  }
  if (param.lexeme.find('.') != std::string::npos)
  {
    std::string::size_type start = param.lexeme.find(':');
    if (start == std::string::npos)
    {
      return false;
    }
    portNum = param.lexeme.substr(start + 1);
    return true;
  }
  portNum = param.lexeme;
  return true;
}
