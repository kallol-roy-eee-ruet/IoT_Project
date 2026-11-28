# Security Policy

## Prototype status

This is an educational prototype, not a safety-certified traffic-control system. Do not use it to control real public-road signals or emergency vehicle movements.

## Do not publish secrets

Never commit:
- Wi-Fi SSIDs/passwords where they are private.
- Blynk Auth Tokens or private template/device credentials.
- ESP-NOW PMK/LMK keys.
- Private RFID UID allow-lists or production credential data.
- Logs/screenshots that expose account tokens or personal identifiers.

If a secret has been committed, deleting it in a later commit is not enough. Revoke/rotate the credential and follow GitHub's repository history cleanup guidance where required.

## Reporting a vulnerability

For a security issue, contact the repository maintainer privately through the contact method listed on the GitHub profile. Do not publish working keys, cloned RFID credentials or an exploit against a deployed system in a public issue.

## Current security limitations

- UID allow-listing is not strong authentication.
- The transmitter is trusted to perform UID authorization.
- Replay protection is limited to the last accepted event ID.
- Keys are demo placeholders and require private provisioning.
