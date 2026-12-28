# Security Policy

## Supported versions

Only the [latest release](https://github.com/clharrysmith611/SPELL_CHECKER/releases/latest)
receives security fixes.

## Reporting a vulnerability

Please **do not** open a public issue for security problems.

Report vulnerabilities privately through GitHub:
[**Report a vulnerability**](https://github.com/clharrysmith611/SPELL_CHECKER/security/advisories/new)
(*Security* tab → *Report a vulnerability*).

Include a description of the issue, the affected version, and steps to reproduce. You can expect an
initial response within a few days. Once a fix is available, a new release will be published and
the advisory disclosed.

## Verifying downloads

Every release includes a `SHA256SUMS.txt` file. Verify a download in PowerShell with:

```powershell
Get-FileHash .\Spell-Checker-v1.0.0-win-x64.zip -Algorithm SHA256
```

and compare the result with the matching line in `SHA256SUMS.txt`.
