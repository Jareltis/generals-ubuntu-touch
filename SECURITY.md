# Security

This is a personal project without security support and without a process for reporting
vulnerabilities.

Worth knowing before installing the port: the package runs unconfined on the phone (AppArmor template
`unconfined`, see [ubuntu-touch/README.md](ubuntu-touch/README.md)), and LAN play trusts the other
players on the local network, as the original game does.

Vulnerabilities in the engine code that this port shares with the GeneralsGameCode project can be
reported to that project as its security policy describes:
https://github.com/TheSuperHackers/GeneralsGameCode/blob/main/SECURITY.md
