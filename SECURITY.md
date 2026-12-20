# Security Policy

## Bytecode trust and release hold

Development pins use mruby/c 4.0.0, which does not include the
CVE-2026-86547 fix (`625769f`). Load only trusted, build-time bytecode with
these versions; do not expose bytecode loading to untrusted inputs. The
Blink CRC, RITE0400 header, and length checks are not security mitigations.

OpenBlink 0.4.0 and its dependency releases are on hold until an official
mruby/c release includes the fix, both SDK dependencies adopt it, and the
fixed integrations are verified. The current Registry dependency floor is
for packaging development only and must not be used for a public release.

## Reporting a Vulnerability

Please [report vulnerabilities privately on GitHub](https://github.com/OpenBlink/openblink/security/advisories/new).
Do not include vulnerability details in a public issue or pull request.
