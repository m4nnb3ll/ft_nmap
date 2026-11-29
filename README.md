![img](https://i.postimg.cc/2jkzL5Ng/ft-nmap-workspace.png)
# Ft Nmap

FtNmap is a reimplementation of `Nmap` in C, supporting multiple addresses, ports, and scans types.
It supports the usage of multiple threads to improve performance and the `pcap` library to handle scan responses.

## Requirements

You have to be on a Linux environment, and have `sudo` access.

- [ make ]( https://www.gnu.org/software/make )
- [ gcc ]( https://gcc.gnu.org/ )

## Usage

1. Compilation
    
    ```sh
    make
    ```

1. Display help

    ```sh
    sudo ./bin/release/ft_nmap --help
    ```

## Dependencies
### Libpcap-dev
`sudo apt install libpcap-dev`

## Resources
- https://nmap.org
- https://github.com/nmap/nmap
- https://nmap.org/book/man.html


## Troubleshoot ( 42 VM )

1. Install a Linux VM : https://www.osboxes.org/linux-mint/
1. Extract it into `/goinfre/$USER/VBox`
1. Create a new VM, give it a name and use the extracted `.vdi`
1. Add project folder to the `shared folder`
1. Start the VM ( password: osboxes.org )
1. Add `vboxsf` group to user to access the `shared folder`
    ```sh
    sudo usermod -aG vboxsf "$USER"
    ```
1. Logout and reconnect
1. Install packages
    ```sh
    sudo apt update
    sudo apt install build-essential gcc-14 libpcap-dev
    ```
1. Update `gcc` default version
    ```sh
    sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-13 130
    sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-14 140
    sudo update-alternatives --config gcc
    ```
