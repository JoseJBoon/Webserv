/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   webserv.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 17:18:13 by jboon             #+#    #+#             */
/*   Updated: 2026/01/05 14:00:46 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef WEBSERV_H_
#define WEBSERV_H_

#include <sys/socket.h>

#include <atomic>
#include <cstddef>
#include <string>

extern std::atomic<bool> g_shutdown;

void setupSignals(void);
int LoadConfigs(int argc, char* argv[]);
std::size_t NextPOT(std::size_t n);
std::string GetNameInfo(struct sockaddr* addr, socklen_t addrlen);
std::string GetSocketInfo(int sfd);
bool starts_with(std::string_view s, std::string_view prefix);

#endif  // WEBSERV_H_
