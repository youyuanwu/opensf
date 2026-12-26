// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module opensf.communication.tcp.protocol;

using namespace Communication::TcpServiceCommunication;

wchar_t const Constants::ListenAddressPathDelimiter = L'+';
wchar_t const Constants::FabricServiceCommunicationAction[] = L"FabricServiceCommunication";
wchar_t const Constants::ConnectAction[] = L"Connect";
wchar_t const Constants::ConnectActorDelimiter = L',';
