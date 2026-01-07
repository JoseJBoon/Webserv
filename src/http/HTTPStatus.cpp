/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPStatus.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/07 17:14:27 by bewong            #+#    #+#             */
/*   Updated: 2026/01/07 17:14:27 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPStatus.hpp"

#include "http/HTTPValidator.hpp"

HTTPStatus ToStatus(ValidationResult vr)
{
  switch (vr)
  {
    case ValidationResult::OK:
      return HTTPStatus::OK;
    case ValidationResult::BadRequest:
      return HTTPStatus::BAD_REQUEST;
    case ValidationResult::URITooLong:
      return HTTPStatus::URI_TOO_LONG;
    case ValidationResult::PayloadTooLarge:
      return HTTPStatus::PAYLOAD_TOO_LARGE;
    case ValidationResult::NotImplemented:
      return HTTPStatus::NOT_IMPLEMENTED;
    case ValidationResult::VersionNotSupported:
      return HTTPStatus::INTERNAL_SERVER_ERROR;
    default:
      return HTTPStatus::INTERNAL_SERVER_ERROR;
  }
}
