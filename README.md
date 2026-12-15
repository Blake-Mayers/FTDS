# File Tampering Detection Simulator (FTDS)

A C++ Linux filesystem integrity monitor that tracks file metadata and contents across scans. FTDS records file sizes, creation and modification timestamps, and SHA-256 hashes to detect file creations, modifications, deletions, and renames while preserving snapshot history across file renames.

## Prerequisites

* [Docker](https://docs.docker.com/get-docker/) installed and running on your machine.

## Getting Started

1. **Clone the repository:**
   ```bash
   git clone https://github.com/Blake-Mayers/FTDS.git
   cd FTDS
   ```

2. **Build the Docker image:**
   ```bash
   docker build -t ftds .
   ```

3. **Start the container and launch the simulator:**
   ```bash
   docker run -it --rm ftds:latest
   ./ftds
   ```
   > **Note:** `-it` attaches an interactive terminal session, and `--rm` automatically removes the container when you exit.

## Available Commands

Once `./ftds` is running, enter any of the following commands at the prompt:

| Command | Description |
| :--- | :--- |
| `scan` | Scans `/home/test/working` and its subdirectories, building a baseline on the first run and reporting changes on subsequent scans. |
| `print` | Displays all tracked files and their recorded metadata snapshots. |
| `print -a` | Displays all tracked files sorted alphabetically by path. |
| `clear` | Clears the terminal screen. |
| `help` | Displays usage instructions and available flags. |
| `exit` | Exits the simulator. |

> **Scanner Behavior:** Hidden files and directories (starting with `.`) and symbolic links are skipped during traversal. All commands are case sensitive.

## Testing File Changes

Because FTDS monitors `/home/test/working`, you can simulate file tampering while the program is running using either method below:

* **Option 1: Suspend and resume in one terminal**
  1. Press `Ctrl+Z` while `./ftds` is running to suspend it to the background.
  2. Create, edit, rename (`mv`), or delete files inside `/home/test`.
  3. Run `fg` to bring `./ftds` back to the foreground and run `scan`.

* **Option 2: Open a second shell in the running container**
  1. Find the running container's name or ID on your host machine:
     ```bash
     docker ps
     ```
  2. Open a second interactive bash session in that container:
     ```bash
     docker exec -it <container_name_or_id> bash
     ```
  3. Use the second terminal to modify files in `/home/test` while running `scan` and `print` in the first terminal.

> **Note:** both nano and vim are included in the Docker image for your convenience.
