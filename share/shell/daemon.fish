# SPDX-License-Identifier: GPL-3.0-or-later
# The Daemon shell: theme, prompt and a few shortcuts for the fish that ships with Daemon. It only applies to Daemon's
# integrated terminal. Your own additions go into ~/.config/daemon/shell.fish.

# Daemon starts fish with a private XDG_CONFIG_HOME so your own fish setup is left alone. Programs started from this shell must
# see your normal environment, so put it back (fish has already chosen its folders by now).
if set -q DAEMON_ORIG_XDG_CONFIG_HOME
    set -gx XDG_CONFIG_HOME $DAEMON_ORIG_XDG_CONFIG_HOME
    set -e DAEMON_ORIG_XDG_CONFIG_HOME
else
    set -e XDG_CONFIG_HOME
end

status is-interactive; or exit

set -g fish_history daemon        # its own history file, apart from any other fish
set -g fish_term24bit 1

# ---- colours: the same palette as the editor
set -g fish_color_normal d1d4da
set -g fish_color_command 56a8f5
set -g fish_color_keyword cf8e6d
set -g fish_color_param d1d4da
set -g fish_color_option aeb2bb
set -g fish_color_quote 6aab73
set -g fish_color_redirection c586c0
set -g fish_color_end cf8e6d
set -g fish_color_operator c586c0
set -g fish_color_escape b5cea8
set -g fish_color_comment 6c7280
set -g fish_color_error e5484d
set -g fish_color_autosuggestion 565962
set -g fish_color_valid_path --underline
set -g fish_color_selection --background=4d171c
set -g fish_color_search_match --background=5a4a22
set -g fish_color_history_current --bold
set -g fish_color_cancel 8a8e98
set -g fish_color_cwd 4ec9b0
set -g fish_color_user 8a8e98
set -g fish_color_host 8a8e98
set -g fish_pager_color_completion d1d4da
set -g fish_pager_color_description 8a8e98
set -g fish_pager_color_prefix e0454d --bold
set -g fish_pager_color_progress 8a8e98 --background=1a1c21
set -g fish_pager_color_selected_background --background=4d171c
set -g fish_pager_color_selected_completion ffffff
set -g fish_pager_color_selected_description d1d4da
set -g fish_pager_color_selected_prefix ff6b72 --bold

# ---- prompt:  folder  branch*  >
set -g __daemon_accent b01e23

function fish_greeting
    set_color $__daemon_accent
    echo -n 'Daemon shell'
    set_color 565962
    echo "  -  fish $version"
    set_color normal
end

function __daemon_git
    command -q git; or return
    set -l branch (command git symbolic-ref --short HEAD 2>/dev/null; or command git rev-parse --short HEAD 2>/dev/null)
    test -n "$branch"; or return
    set_color 8a8e98
    echo -n '  '$branch
    set -l dirty (command git status --porcelain --ignore-submodules=dirty 2>/dev/null | head -n 1)
    if test -n "$dirty"
        set_color e5c07b
        echo -n '*'
    end
end

function fish_prompt
    set -l last $status
    set_color 4ec9b0
    echo -n (prompt_pwd --dir-length=0 --full-length-dirs=2)
    __daemon_git
    if test $last -eq 0
        set_color e0454d
    else
        set_color e5484d
        echo -n "  [$last]"
    end
    echo -n ' > '
    set_color normal
end

function fish_right_prompt
    if test -n "$CMD_DURATION"; and test $CMD_DURATION -gt 2000
        set_color 565962
        echo -n (math -s1 $CMD_DURATION / 1000)'s'
        set_color normal
    end
end

function fish_mode_prompt
end

# ---- shortcuts
abbr --add ll 'ls -lh'
abbr --add la 'ls -lAh'
abbr --add .. 'cd ..'
abbr --add gs 'git status'
abbr --add gd 'git diff'
abbr --add gl 'git log --oneline --graph -20'
abbr --add cb 'cmake --build'

# ---- yours
set -l mine $HOME/.config/daemon/shell.fish
if set -q XDG_CONFIG_HOME
    set mine $XDG_CONFIG_HOME/daemon/shell.fish
end
test -r $mine; and source $mine
