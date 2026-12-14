using System.Diagnostics;
using System.Text;
using CTFAK.Utils;
using Microsoft.Win32;

public class Compiler
{

	// returns the built executable path
	public string? Compile(BuildType buildType, DirectoryInfo outputPath, string executableName)
	{
		if (buildType == BuildType.SourceCode) return null;

		if (buildType == BuildType.WindowsDebug || buildType == BuildType.WindowsRelease)
		{
			string config = buildType == BuildType.WindowsDebug ? "Debug" : "Release";
			DirectoryInfo buildDir = new DirectoryInfo(Path.Combine(outputPath.FullName, "build", "windows"));
			buildDir.Create();

			string buildTypeArg = IsToolchainComponentInstalled("Ninja") ? "" : " -DCMAKE_BUILD_TYPE=" + config;
			ConfigureAndBuild(buildDir, GetCMakeExecutablePath(), GetToolchainConfig() + buildTypeArg + " ../..", config);

			string binDir = Path.Combine(buildDir.FullName, "bin");
			string[] candidates = { Path.Combine(binDir, config, executableName + ".exe"), Path.Combine(binDir, executableName + ".exe") };
			return candidates.FirstOrDefault(File.Exists);
		}
		else if (buildType == BuildType.Web)
		{
			DirectoryInfo buildDir = new DirectoryInfo(Path.Combine(outputPath.FullName, "build", "web"));
			buildDir.Create();

			ConfigureAndBuild(buildDir, GetEmsdkEmcmakeExecutablePath(), GetCMakeExecutablePath() + " ../.. " + GetToolchainConfig(true), "Release");
		}
		else if (buildType == BuildType.Switch)
		{
			string projectDir = ToWslPath(outputPath.FullName);
			string buildDir = $"{projectDir}/build/switch";

			string? depsCache = GetSharedDepsCacheDirectory();
			string depsCacheEnv = depsCache != null ? $"NUCLEARRT_DEPS_CACHE='{ToWslPath(depsCache)}' " : "";

			string command = $"bash -ic \"source /etc/profile.d/devkit-env.sh && {depsCacheEnv}catnip -T Switch -S '{projectDir}' -B '{buildDir}'\"";

			int wslExitCode = RunProcess("wsl", command);
			if (wslExitCode != 0)
			{
				Logger.Log($"WSL failed with exit code {wslExitCode}", LogLevel.Error);
				throw new Exception("WSL failed to generate the project files");
			}
		}

		return null;
	}

	// only rerun configure if the build dir has no cache or the configure command changed
	static void ConfigureAndBuild(DirectoryInfo buildDir, string configureExe, string configureArgs, string config)
	{
		string stampPath = Path.Combine(buildDir.FullName, "nuclearrt-configure.stamp");
		string configureCommand = configureExe + " " + configureArgs;

		bool configured = File.Exists(Path.Combine(buildDir.FullName, "CMakeCache.txt")) && File.Exists(stampPath) && File.ReadAllText(stampPath) == configureCommand;

		if (!configured)
		{
			Configure(buildDir, configureExe, configureArgs, stampPath, configureCommand);
		}
		else
		{
			Logger.Log("Build directory already configured, skipping CMake configure");
		}

		Logger.Log($"Building...");
		int buildExitCode = RunProcess(GetCMakeExecutablePath(), "--build . --parallel --config " + config, buildDir.FullName);

		if (buildExitCode != 0)
		{
			Logger.Log($"Build failed with exit code {buildExitCode}", LogLevel.Error);
			throw new Exception("Build failed");
		}
	}

	static void Configure(DirectoryInfo buildDir, string configureExe, string configureArgs, string stampPath, string configureCommand)
	{
		File.Delete(stampPath);

		Logger.Log($"Running CMake to generate the project files...");
		int cmakeExitCode = RunProcess(configureExe, configureArgs, buildDir.FullName);

		if (cmakeExitCode != 0)
		{
			Logger.Log($"CMake failed with exit code {cmakeExitCode}", LogLevel.Error);
			throw new Exception("CMake failed to generate the project files");
		}

		File.WriteAllText(stampPath, configureCommand);
	}

	static string ToWslPath(string windowsPath)
	{
		string full = Path.GetFullPath(windowsPath).Replace('\\', '/');
		return "/mnt/" + char.ToLowerInvariant(full[0]) + full[2..];
	}

	static Process? runningProcess;

	public static void KillRunningProcess()
	{
		try { runningProcess?.Kill(entireProcessTree: true); }
		catch (Exception e) when (e is InvalidOperationException || e is System.ComponentModel.Win32Exception) { } // already exited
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

		runningProcess = process;

		process.OutputDataReceived += (sender, e) =>
		{
			if (e.Data != null)
			{
				Logger.Log(e.Data);
			}
		};

		process.ErrorDataReceived += (sender, e) =>
		{
			if (e.Data != null)
			{
				Logger.Log(e.Data);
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

		string? depsCache = GetSharedDepsCacheDirectory();
		if (depsCache != null)
			config.Append($"-DNUCLEARRT_DEPS_CACHE=\"{depsCache.Replace('\\', '/')}\" ");

		string? prebuiltDeps = GetPrebuiltDepsDirectory(isWebBuild);
		if (prebuiltDeps != null)
			config.Append($"-DNUCLEARRT_PREBUILT_DEPS=\"{prebuiltDeps.Replace('\\', '/')}\" ");

		return config.ToString();
	}

	// sdl deps are bundled with toolchain
	static string? GetPrebuiltDepsDirectory(bool isWebBuild)
	{
		if (!IsToolchainComponentInstalled(isWebBuild ? "Emsdk" : "Zig")) return null;

		DirectoryInfo? toolchainDir = GetToolchainDirectory();
		if (toolchainDir == null) return null;

		string dir = Path.Combine(toolchainDir.FullName, "prebuilt", isWebBuild ? "web" : "windows");
		return Directory.Exists(dir) ? dir : null;
	}

	// if toolchain folder exists then store deps there
	static string? GetSharedDepsCacheDirectory()
	{
		DirectoryInfo? toolchainDir = GetToolchainDirectory();
		if (toolchainDir == null || !toolchainDir.Exists) return null;

		string cacheDir = Path.Combine(toolchainDir.FullName, "deps");
		try
		{
			Directory.CreateDirectory(cacheDir);
			string probe = Path.Combine(cacheDir, ".write-test");
			File.WriteAllText(probe, "");
			File.Delete(probe);
			return cacheDir;
		}
		catch (Exception e) when (e is UnauthorizedAccessException || e is IOException)
		{
			return null;
		}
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
