/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   main.cpp                                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/13 17:24:28 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/14 15:40:25 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>
#include <atomic>
#include <csignal>

std::atomic<bool> g_shutdown(false);

void	signalHandler(int sig)
{
	if (sig == SIGINT || sig == SIGTERM)
		g_shutdown.store(true);
}

void setupSignals()
{
	struct sigaction sa;
	sa.sa_handler = signalHandler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGINT, &sa, nullptr);
	sigaction(SIGTERM, &sa, nullptr);
	sigaction(SIGTSTP, &sa, nullptr);
}

int main(void)
{
  std::cout << "Webserv goes brbrbrbr" << std::endl;
  return (0);
}
