-- ESP-IDF project settings for neovim (exrc / .nvim.lua)
--
-- Board: ESP32   Port: /dev/ttyUSB0
-- Sources the ESP-IDF environment before running idf.py.

local PORT = "/dev/ttyUSB0"
local PROJECT = vim.fn.fnamemodify(vim.fn.expand("<sfile>"), ":p:h")
local IDF_EXPORT = "/home/mason/.espressif/tools/activate_idf_v6.0.2.sh"

-- Build an `idf.py <args>` command with the IDF environment sourced first.
local function idf(args)
    return string.format('. %s >/dev/null && idf.py -C %s %s',
        vim.fn.shellescape(IDF_EXPORT), vim.fn.shellescape(PROJECT), args)
end

-- Save all and build
vim.keymap.set("n", "<leader>B", function()
    vim.cmd("wa")
    vim.cmd("!" .. idf("build"))
end, { desc = "ESP-IDF: save all and build" })

-- Build and flash
vim.keymap.set("n", "<leader>R", function()
    vim.cmd("wa")
    vim.cmd("!" .. idf(string.format("-p %s flash", PORT)))
end, { desc = "ESP-IDF: build and flash" })

-- Serial monitor in a terminal split. Closing the split stops the monitor:
-- bufhidden=wipe wipes the terminal buffer when its window closes, which
-- terminates the underlying idf.py monitor job.
vim.keymap.set("n", "<leader>M", function()
    vim.cmd("botright vsplit")
    vim.cmd("terminal " .. idf(string.format("-p %s monitor", PORT)))
    vim.bo.bufhidden = "wipe"
    vim.cmd("startinsert")
end, { desc = "ESP-IDF: serial monitor (terminal split)" })
