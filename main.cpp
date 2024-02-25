#include <iostream>
#include <string>
#include <filesystem>
#include <cxxopts.hpp>
#include "cli/init.hpp"
#include "core/add.hpp"
#include "core/commit.hpp"
#include "core/status.hpp"
#include "cli/branch.hpp"
#include "cli/merge.hpp"
#include "cli/log.hpp"
#include "storage/file_manager.hpp"

#ifdef _WIN32
#include <windows.h>
#endif


namespace fs = std::filesystem;
using namespace mygit;

// 查找 .mygit 目录
std::string findGitDir(const std::string& startPath = ".") {
    fs::path current = fs::absolute(startPath);
    
    while (true) {
        fs::path gitDir = current / ".mygit";
        if (fs::exists(gitDir) && fs::is_directory(gitDir)) {
            return gitDir.string();
        }
        
        if (current == current.root_path()) {
            break;
        }
        
        current = current.parent_path();
    }
    
    return "";
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // 设置控制台为 UTF-8 输出
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "---mygit---" << std::endl;
    cxxopts::Options options("mygit", "一个简化版的 Git 版本控制系统");
    
    options.add_options()
        ("init", "初始化一个新的仓库", cxxopts::value<std::string>()->implicit_value("."))
        ("add", "添加文件到暂存区", cxxopts::value<std::vector<std::string>>())
        ("commit", "提交更改", cxxopts::value<std::string>())
        ("m,message", "提交消息", cxxopts::value<std::string>())
        ("status", "显示仓库状态")
        ("branch", "分支操作", cxxopts::value<std::string>())
        ("b,create-branch", "创建新分支", cxxopts::value<std::string>())
        ("d,delete-branch", "删除分支", cxxopts::value<std::string>())
        ("checkout", "切换分支", cxxopts::value<std::string>())
        ("merge", "合并分支", cxxopts::value<std::string>())
        ("log", "显示提交历史")
        ("h,help", "显示帮助信息");
    
    try {
        auto result = options.parse(argc, argv);
        
        // 显示帮助信息
        if (result.count("help") || argc == 1) {
            std::cout << options.help() << std::endl;
            return 0;
        }
        
        // init 命令
        if (result.count("init")) {
            std::string path = result["init"].as<std::string>();
            if (path == ".") {
                path = fs::current_path().string();
            }
            
            if (!Init::initRepository(path)) {
                return 1;
            }
            return 0;
        }
        
        // 查找 .mygit 目录
        std::string gitDir = findGitDir();
        if (gitDir.empty()) {
            std::cerr << "错误：不是 MyGit 仓库（或任何父目录）。\n";
            std::cerr << "运行 'mygit init' 初始化仓库。\n";
            return 1;
        }
        
        // add 命令
        if (result.count("add")) {
            auto files = result["add"].as<std::vector<std::string>>();
            Add add(gitDir);
            
            bool success = true;
            for (const auto& file : files) {
                if (file == "." || file == "*") {
                    success = add.addAll() && success;
                } else {
                    success = add.addFile(file) && success;
                }
            }
            
            if (!success) {
                std::cerr << "警告：部分文件添加失败。\n";
                return 1;
            }
            return 0;
        }
        
        // commit 命令
        if (result.count("commit")) {
            std::string message;
            if (result.count("message")) {
                message = result["message"].as<std::string>();
            } else {
                message = result["commit"].as<std::string>();
            }
            
            if (message.empty()) {
                std::cerr << "错误：必须提供提交消息。\n";
                return 1;
            }
            
            // 获取作者信息（从配置或环境变量）
            std::string author = "Unknown <unknown@example.com>";
            // TODO: 从配置文件读取作者信息
            
            Commit commit(gitDir);
            std::string commitHash = commit.createCommit(message, author);
            
            if (commitHash.empty()) {
                std::cerr << "错误：提交失败。\n";
                return 1;
            }
            
            std::cout << "提交成功: " << commitHash.substr(0, 8) << "...\n";
            return 0;
        }
        
        // status 命令
        if (result.count("status")) {
            Status status(gitDir);
            status.printStatus();
            return 0;
        }
        
        // branch 命令
        if (result.count("create-branch")) {
            std::string branchName = result["create-branch"].as<std::string>();
            Branch branch(gitDir);
            
            if (!branch.createBranch(branchName)) {
                return 1;
            }
            
            std::cout << "已创建分支 '" << branchName << "'\n";
            return 0;
        }
        
        if (result.count("delete-branch")) {
            std::string branchName = result["delete-branch"].as<std::string>();
            Branch branch(gitDir);
            
            if (!branch.deleteBranch(branchName)) {
                return 1;
            }
            
            std::cout << "已删除分支 '" << branchName << "'\n";
            return 0;
        }
        
        if (result.count("checkout")) {
            std::string branchName = result["checkout"].as<std::string>();
            Branch branch(gitDir);
            
            if (!branch.checkoutBranch(branchName)) {
                return 1;
            }
            return 0;
        }
        
        if (result.count("branch")) {
            Branch branch(gitDir);
            auto branches = branch.listBranches();
            std::string currentBranch = branch.getCurrentBranch();
            
            for (const auto& b : branches) {
                if (b == currentBranch) {
                    std::cout << "* " << b << "\n";
                } else {
                    std::cout << "  " << b << "\n";
                }
            }
            return 0;
        }
        
        // merge 命令
        if (result.count("merge")) {
            std::string branchName = result["merge"].as<std::string>();
            Merge merge(gitDir);
            
            MergeResult result = merge.mergeBranch(branchName);
            
            if (!result.success) {
                return 1;
            }
            
            if (result.hasConflicts) {
                std::cerr << "合并完成，但有冲突需要解决。\n";
                return 1;
            }
            
            return 0;
        }
        
        // log 命令
        if (result.count("log")) {
            Log log(gitDir);
            log.printLog();
            return 0;
        }
        
        std::cerr << "错误：未知命令。使用 'mygit --help' 查看帮助。\n";
        return 1;
        
    } catch (const cxxopts::exceptions::exception& e) {
        std::cerr << "错误：解析命令行参数失败: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
