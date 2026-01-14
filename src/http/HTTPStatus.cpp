
/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPStatus.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/13 19:07:24 by bewong        #+#    #+#                 */
/*   Updated: 2026/01/13 19:07:24 by bewong        ########   odam.nl         */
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
      return HTTPStatus::HTTP_VERSION_NOT_SUPPORTED;
    default:
      return HTTPStatus::INTERNAL_SERVER_ERROR;
  }
}

std::string_view ToReasonPhrase(HTTPStatus status)
{
  switch (status)
  {
    case HTTPStatus::OK:
      return "OK";
    case HTTPStatus::BAD_REQUEST:
      return "Bad Request";
    case HTTPStatus::NOT_IMPLEMENTED:
      return "Not Implemented";
    case HTTPStatus::PAYLOAD_TOO_LARGE:
      return "Payload Too Large";
    case HTTPStatus::URI_TOO_LONG:
      return "URI Too Long";
    case HTTPStatus::HTTP_VERSION_NOT_SUPPORTED:
      return "HTTP Version Not Supported";
    case HTTPStatus::INTERNAL_SERVER_ERROR:
      return "Internal Server Error";
    default:
      return "Error";
  }
}
