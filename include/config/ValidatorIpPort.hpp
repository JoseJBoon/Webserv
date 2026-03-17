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

#include <map>
#include <string>
#include <optional>

#include "Lexer.hpp"
#include "Parser.hpp"

#ifndef VALIDATORIPPORT_HPP
#define VALIDATORIPPORT_HPP

class ValidatorIpPort
{
  public:
    ValidatorIpPort(Lexer& lexer);
    ValidatorIpPort(const ValidatorIpPort& other) = delete;
    ValidatorIpPort& operator=(const ValidatorIpPort& other) = delete;
    ValidatorIpPort(ValidatorIpPort&& other) = delete;
    ValidatorIpPort&& operator=(ValidatorIpPort&& other) = delete;
    ~ValidatorIpPort() = default;

    std::optional<std::string> GetNormalizedIpv6(const std::string& ipv6) const;


    void ValidateIpv4(Node& param, const std::string& ipv4);
    bool ValidateDoubleColon(Node& param, const std::string& ipv6);
    bool ExpandIpv6Left(Node& param, const std::string& ipv6, std::array<std::string, 8>& quartets,
                        std::size_t& numQuartets, bool hasZeroCompression);
    bool ExpandIpv6Right(Node& param, const std::string& ipv6, std::array<std::string, 8>& quartets,
                         std::size_t& numQuartets, bool hasZeroCompression);
    bool ExpandIpv6(Node& param, const std::string& ipv6, std::array<std::string, 8>& quartets);
    void ValidateQuartets(Node& param, std::array<std::string, 8>& quartets);
    void NormalizeIpv6(std::array<std::string, 8>& quartets, const std::string& ipv6, std::string& expandedIpv6);
    void ValidateIpv6(Node& param, const std::string& ipv6, std::string& expandedIpv6);
    void ValidatePortNum(Node& param, const std::string& portNum);
    bool ExtractIpv4(Node& param, std::string& ipv4);
    bool ExtractIpv6(Node& param, std::string& ipv6);
    bool ExtractPortNum(Node& param, std::string& portNum);

  private:
    std::string BuildErrorMessage(std::string_view errorType, std::string_view message, std::size_t idx);
    void Error(std::string_view error_type, std::string_view message, Node& node, std::size_t idx);
    Lexer& lexer_;
    bool error_;
    std::map<std::string, std::string> normalizedIpv6Adresses_;

    static constexpr std::string_view kRed_ = "\033[31m";
    static constexpr std::string_view kReset_ = "\033[0m";
};

#endif