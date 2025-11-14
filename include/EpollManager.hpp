/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   EpollManager.hpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 15:42:09 by bewong        #+#    #+#                 */
/*   Updated: 2025/11/14 16:05:00 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */


#ifndef	EPOLLMANAGER_HPP
#define EPOLLMANAGER_HPP

#include <string>
#include <functional>
#include <unordered_map>


class EpollManager
{
	public:
		using EventCallback = std::function<void(uint32_t events)>;

		EpollManager();
		~EpollManager();

		void addFd(int fd, uint32_t events, EventCallback cb);
		void removeFd(int fd);
		void eventLoop();

	private:
		int										epFd_;
		std::unordered_map<int, EventCallback>	callbacks_;
};
#endif //EPOLLMANAGER_HPP_
