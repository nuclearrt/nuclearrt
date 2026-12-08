using System.Diagnostics;
using System.Text;
using Microsoft.Win32;

public class Compiler
{
	public void Compile(BuildType buildType, DirectoryInfo outputPath)
	{
		if (buildType == BuildType.SourceCode) return;

		if (buildType == BuildType.WindowsDebug || buildType == BuildType.WindowsRelease)
		{
			string config = buildType == BuildType.WindowsDebug ? "Debug" : "Release";
			DirectoryInfo buildDir = new DirectoryInfo(Path.Combine(outputPath.FullName, "build", "windows"));
			buildDir.Create();

			CTFAK.Utils.Logger.Log($"Running CMake to generate the project files...");
			string buildTypeArg = IsToolchainComponentInstalled("Ninja") ? "" : " -DCMAKE_BUILD_TYPE=" + config;
			int cmakeExitCode = RunProcess(GetCMakeExecutablePath(), GetToolchainConfig() + buildTypeArg + " ../..", buildDir.FullName);

			if (cmakeExitCode != 0)
			{
				CTFAK.Utils.Logger.Log($"CMake failed with exit code {cmakeExitCode}");
				throw new Exception("CMake failed to generate the project files");
			}

			CTFAK.Utils.Logger.Log($"Building...");
			int buildExitCode = RunProcess(GetCMakeExecutablePath(), "--build . --parallel --config " + config, buildDir.FullName);

			if (buildExitCode != 0)
			{
				CTFAK.Utils.Logger.Log($"Build failed with exit code {buildExitCode}");
				throw new Exception("Build failed");
			}

		}
		else if (buildType == BuildType.Web)
		{
			DirectoryInfo buildDir = new DirectoryInfo(Path.Combine(outputPath.FullName, "build", "web"));
			buildDir.Create();

			CTFAK.Utils.Logger.Log($"Running emcmake cmake to generate the project files...");
			int cmakeExitCode = RunProcess(GetEmsdkEmcmakeExecutablePath(), GetCMakeExecutablePath() + " ../.. " + GetToolchainConfig(true), buildDir.FullName);

			if (cmakeExitCode != 0)
			{
				CTFAK.Utils.Logger.Log($"CMake failed with exit code {cmakeExitCode}");
				throw new Exception("CMake failed to generate the project files");
			}

			CTFAK.Utils.Logger.Log($"Building...");
			int buildExitCode = RunProcess(GetCMakeExecutablePath(), "--build . --parallel --config Release", buildDir.FullName);

			if (buildExitCode != 0)
			{
				CTFAK.Utils.Logger.Log($"Build failed with exit code {buildExitCode}");
				throw new Exception("Build failed");
			}
		}
		else if (buildType == BuildType.Switch)
		{
			string projectDir = ToWslPath(outputPath.FullName);
			string buildDir = $"{projectDir}/build/switch";

			string command = $"bash -ic \"source /etc/profile.d/devkit-env.sh && catnip -T Switch -S '{projectDir}' -B '{buildDir}'\"";

			int wslExitCode = RunProcess("wsl", command);
			if (wslExitCode != 0)
			{
				CTFAK.Utils.Logger.Log($"WSL failed with exit code {wslExitCode}");
				throw new Exception("WSL failed to generate the project files");
			}
		}
	}

	static string ToWslPath(string windowsPath)
	{
		string full = Path.GetFullPath(windowsPath).Replace('\\', '/');
		return "/mnt/" + char.ToLowerInvariant(full[0]) + full[2..];
	}

	static int RunProcess(string command, string arguments = "", string workingDirectory = "")
	{
		ProcessStartInfo processInfo = new ProcessStartInfo(command, arguments);
		processInfo.WorkingDirectory = workingDirectory;
		processInfo.CreateNoWindow = true;
		processInfo.UseShellExecute = false;
		processInfo.RedirectStandardOutput = true;
		processInfo.RedirectStandardError = true;
		Process? process = Process.Start(processInfo);

		if (process == null)
		{
			throw new Exception($"Failed to start process {command} {arguments}");
		}

		process.OutputDataReceived += (sender, e) =>
		{
			if (e.Data != null)
			{
				CTFAK.Utils.Logger.Log(e.Data);
			}
		};

		process.ErrorDataReceived += (sender, e) =>
		{
			if (e.Data != null)
			{
				CTFAK.Utils.Logger.Log(e.Data);
			}
		};

		process.BeginOutputReadLine();
		process.BeginErrorReadLine();
		process.WaitForExit();

		return process.ExitCode;
	}

	static string GetCMakeExecutablePath()
	{
		if (IsToolchainComponentInstalled("CMake"))
		{
			return Path.Combine(GetToolchainDirectory()?.FullName ?? string.Empty, "cmake", "bin", "cmake.exe");
		}
		return "cmake";
	}

	static string GetEmsdkEmcmakeExecutablePath()
	{
		if (IsToolchainComponentInstalled("Emsdk"))
		{
			return Path.Combine(GetToolchainDirectory()?.FullName ?? string.Empty, "emsdk", "upstream", "emscripten", "emcmake.exe");
		}
		return "emcmake";
	}

	static string GetToolchainConfig(bool isWebBuild = false)
	{
		StringBuilder config = new();

		if (IsToolchainComponentInstalled("Ninja"))
		{
			if (isWebBuild)
			{
				config.Append($"-G \"Ninja\" ");
				config.Append($"-DCMAKE_BUILD_TYPE=\"Release\" ");
			}
			else
			{
				config.Append($"-G \"Ninja Multi-Config\" ");
				config.Append($"-DCMAKE_CONFIGURATION_TYPES=\"Debug;Release\" ");
			}

			config.Append($"-DCMAKE_MAKE_PROGRAM=\"{Path.Combine(GetToolchainDirectory()?.FullName, "ninja", "ninja.exe")}\" ");
		}

		if (!isWebBuild && IsToolchainComponentInstalled("Zig"))
		{
			config.Append($"-DCMAKE_TOOLCHAIN_FILE=\"{Path.Combine(GetToolchainDirectory().FullName, "zig", "zig-toolchain.cmake")}\" ");
		}

		return config.ToString();
	}

	static bool IsToolchainComponentInstalled(string componentName)
	{
		using RegistryKey? key = Registry.LocalMachine.OpenSubKey("Software\\shishkabob\\NuclearRT\\Toolchain");
		return key != null && key.GetValue($"Has{componentName}") as int? == 1;
	}

	static DirectoryInfo? GetToolchainDirectory()
	{
		using RegistryKey? key = Registry.LocalMachine.OpenSubKey("Software\\shishkabob\\NuclearRT\\Toolchain");
		return key != null ? new DirectoryInfo(key.GetValue($"InstallDir") as string ?? string.Empty) : null;
	}
}
