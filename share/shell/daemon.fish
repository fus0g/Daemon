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

# ---- icons (Nerd Font symbols ship with Daemon; plain text when the terminal font has none)
if test "$DAEMON_ICONS" != 0
    set -g __i_dir \uf07c
    set -g __i_git \ue0a0
    set -g __i_cpp \ue61d
    set -g __i_rust \ue7a8
    set -g __i_node \ue718
    set -g __i_py \ue73c
    set -g __i_time \uf017
    set -g __i_jobs \uf013
    set -g __i_ssh \uf233
    set -g __i_file \uf15b
    set -g __i_md \ue73e
    set -g __i_img \uf1c5
    set -g __i_zip \uf1c6
    set -g __i_cfg \ue615
    set -g __i_arrow \u276f
else
    for i in dir git cpp rust node py time jobs ssh file md img zip cfg
        set -g __i_$i ''
    end
    set -g __i_arrow '>'
end

# ---- prompt: two lines (where you are / what you type); finished prompts shrink to the arrow
set -g fish_transient_prompt 1
set -g __daemon_accent b01e23

function fish_greeting
    set_color $__daemon_accent --bold
    echo -n 'Daemon shell'
    set_color normal
    set_color 565962
    echo "  fish $version  -  type shell-help for the shortcuts"
    set_color normal
end

# One `git status` gives branch, ahead / behind and the counts (cheap enough for every prompt, never takes git's locks).
function __daemon_git
    command -q git; or return
    set -l lines (command git --no-optional-locks status --porcelain=2 --branch 2>/dev/null)
    or return
    set -l branch (string replace -rf '^# branch\.head ' '' -- $lines)
    if test "$branch" = '(detached)'
        set branch (string replace -rf '^# branch\.oid (.{7}).*' '$1' -- $lines)
    end
    set_color c586c0
    echo -n "  $__i_git $branch"
    set -l ab (string match -r '^# branch\.ab \+(\d+) -(\d+)' -- $lines)
    if set -q ab[2]
        set_color 56a8f5
        test $ab[2] -gt 0; and echo -n " ↑$ab[2]"
        test $ab[3] -gt 0; and echo -n " ↓$ab[3]"
    end
    set -l n (count (string match -r '^u ' -- $lines))
    if test $n -gt 0
        set_color e5484d
        echo -n " !$n"
    end
    set n (count (string match -r '^[12] [MADRCT]' -- $lines))
    if test $n -gt 0
        set_color 6aab73
        echo -n " +$n"
    end
    set n (count (string match -r '^[12] .[MDT]' -- $lines))
    if test $n -gt 0
        set_color e5c07b
        echo -n " ~$n"
    end
    set n (count (string match -r '^\? ' -- $lines))
    if test $n -gt 0
        set_color 8a8e98
        echo -n " ?$n"
    end
end

function __daemon_project
    if test -f CMakeLists.txt
        set_color 56a8f5
        echo -n "  $__i_cpp cmake"
    else if test -f Cargo.toml
        set_color cf8e6d
        echo -n "  $__i_rust rust"
    else if test -f package.json
        set_color 6aab73
        echo -n "  $__i_node node"
    else if test -f pyproject.toml -o -f requirements.txt
        set_color e5c07b
        echo -n "  $__i_py python"
    end
end

function fish_prompt
    set -l last $status
    set -l arrow e0454d
    test $last -ne 0; and set arrow e5484d
    if contains -- --final-rendering $argv   # a prompt that has been used
        set_color 565962
        echo -n "$__i_arrow "
        set_color normal
        return
    end
    if set -q SSH_CONNECTION
        set_color 8a8e98
        echo -n "$__i_ssh $hostname  "
    end
    set_color 4ec9b0 --bold
    echo -n "$__i_dir "(prompt_pwd --dir-length=1 --full-length-dirs=3)
    set_color normal
    __daemon_git
    __daemon_project
    if jobs -q
        set_color 8a8e98
        echo -n "  $__i_jobs "(count (jobs -p))
    end
    if test $last -ne 0
        set_color e5484d
        echo -n "  exit $last"
    end
    echo
    set_color $arrow --bold
    echo -n "$__i_arrow "
    set_color normal
end

function fish_right_prompt
    contains -- --final-rendering $argv; and return
    if test -n "$CMD_DURATION"; and test $CMD_DURATION -gt 2000
        set_color 565962
        echo -n "$__i_time "(math -s1 $CMD_DURATION / 1000)'s'
        set_color normal
    end
end

function fish_mode_prompt
end

# ---- commands
function edit --description 'Open files in the Daemon editor: edit src/main.cpp:42'
    if not set -q argv[1]
        echo 'usage: edit file[:line] ...' >&2
        return 1
    end
    for arg in $argv
        set -l m (string match -r '^(.*?)(?::(\d+))?(?::\d+)?:?$' -- $arg)
        set -l file $m[2]
        set -l line $m[3]
        if not test -f "$file"
            echo "edit: no such file: $file" >&2
            continue
        end
        printf '\e]7777;open;%s;%s\a' "$line" (path resolve -- $file)
    end
end

function mkcd --description 'Make a folder and go into it'
    mkdir -p -- $argv[1]; and cd -- $argv[1]
end

function up --description 'Go up N folders (default 1)'
    set -l n 1
    set -q argv[1]; and set n $argv[1]
    cd (string repeat -n $n '../')
end

function l --description 'List a folder with icons'
    set -l dir .
    set -q argv[1]; and set dir (string trim -r -c / -- $argv[1])
    for d in $dir/*/
        set_color 56a8f5 --bold
        echo "$__i_dir "(path basename -- (string trim -r -c / -- $d))/
    end
    for f in $dir/*
        test -d $f; and continue
        set -l icon $__i_file
        set -l col d1d4da
        switch (string lower -- (path basename -- $f))
            case '*.cpp' '*.cc' '*.cxx' '*.cppm' '*.ixx' '*.c' '*.h' '*.hpp'
                set icon $__i_cpp; set col 56a8f5
            case '*.vert' '*.frag' '*.comp' '*.glsl' '*.geom'
                set icon $__i_cpp; set col c586c0
            case cmakelists.txt '*.cmake' '*.json' '*.toml' '*.yml' '*.yaml' '*.ini' '*.conf'
                set icon $__i_cfg; set col e5c07b
            case '*.md'
                set icon $__i_md; set col 4ec9b0
            case '*.py'
                set icon $__i_py; set col e5c07b
            case '*.rs'
                set icon $__i_rust; set col cf8e6d
            case '*.js' '*.ts'
                set icon $__i_node; set col 6aab73
            case '*.png' '*.jpg' '*.jpeg' '*.svg' '*.gif' '*.webp'
                set icon $__i_img; set col c586c0
            case '*.zip' '*.tar' '*.gz' '*.xz' '*.zst' '*.deb' '*.rpm'
                set icon $__i_zip; set col e5484d
        end
        test -x $f; and set col 6aab73
        set_color $col
        echo "$icon "(path basename -- $f)
    end
    set_color normal
end

function shell-help --description 'The shortcuts of the Daemon shell'
    set_color $__daemon_accent --bold; echo 'Daemon shell'; set_color normal
    printf '  %-22s %s\n' \
        'edit file[:line]' 'open in the editor  (also: e)' \
        'l [folder]' 'list with icons' \
        'mkcd name' 'make a folder and enter it' \
        'up [n]' 'go up n folders' \
        'cfg  /  cb' 'cmake -S . -B build  /  cmake --build build' \
        'gs gd gl ga gc gp' 'git status, diff, log, add, commit, push' \
        'll  la  ..' 'long list, all files, parent folder' \
        'Right arrow' 'accept the grey suggestion' \
        'Tab' 'completions with descriptions' \
        'Ctrl+R' 'search the history'
    echo '  Your own settings: ~/.config/daemon/shell.fish'
end

# ---- shortcuts (expand when you press space or Enter)
abbr --add e 'edit'
abbr --add ll 'ls -lh'
abbr --add la 'ls -lAh'
abbr --add .. 'cd ..'
abbr --add gs 'git status'
abbr --add gd 'git diff'
abbr --add gl 'git log --oneline --graph -20'
abbr --add ga 'git add'
abbr --add gc 'git commit'
abbr --add gp 'git push'
abbr --add cfg 'cmake -S . -B build'
abbr --add cb 'cmake --build build'

# ---- yours
set -l mine $HOME/.config/daemon/shell.fish
if set -q XDG_CONFIG_HOME
    set mine $XDG_CONFIG_HOME/daemon/shell.fish
end
test -r $mine; and source $mine
