using System.Diagnostics;
using System.IO.Compression;

string[] allSteps = ["toolchain", "prebuilt", "exporter", "plugin", "extension", "installer"];
bool skipInstaller = false;
string version = null;
string[] onlySteps = [];
for (int i = 0; i < args.Length; i++)
{
	string arg = args[i];

	if (arg == "--version")
	{
		if (++i >= args.Length) return Fail("--version needs a value");
		version = args[i];
	}
	else if (arg == "--steps")
	{
		if (++i >= args.Length) return Fail("--steps needs steps separated by commas: " + string.Join(", ", allSteps));
		onlySteps = args[i].Split(',').Select(s => s.Trim()).ToArray();
		foreach (string step in onlySteps)
		{
			if (!allSteps.Contains(step)) return Fail($"unknown step '{step}', expected at least one of: {string.Join(", ", allSteps)}");
		}
	}
	else if (arg == "--skip-installer")
	{
		skipInstaller = true;
	}
}

string root = FindRepoRoot();
var sw = Stopwatch.StartNew();

try
{
	foreach (string step in allSteps)
	{
		if (onlySteps.Length > 0 && !onlySteps.Contains(step)) continue;
		Header(step);
		switch (step)
		{
			case "toolchain": await Toolchain.Setup(Path.Combine(root, "setup", "toolchain")); break;
			case "prebuilt": PrebuiltDeps.Build(root); break;
			case "exporter": BuildExporter(); break;
			case "plugin": BuildPlugin(); break;
			case "extension": BuildExtension(); break;
			case "installer": if (!skipInstaller) BuildInstaller(); break;
		}
	}
}
catch (Exception e)
{
	return Fail(e.Message);
}

Console.ForegroundColor = ConsoleColor.Green;
Console.WriteLine($"\nDone in {sw.Elapsed:mm\\:ss}.");
Console.ResetColor();

return 0;

void BuildExporter()
{
	string publishDir = Path.Combine(root, "exporter", "bin", "Release", "net9.0-windows", "publish", "win-x64");
	if (Directory.Exists(publishDir)) Directory.Delete(publishDir, true);

	Run("dotnet", ["publish", Path.Combine(root, "exporter", "exporter.csproj"),
		"-c", "Release", "-r", "win-x64", "--self-contained", "-o", publishDir, "--nologo"], root);
}

void BuildPlugin() =>
	MSBuild(Path.Combine(root, "plugin", "MMF2BuilderDll.vcxproj"), "Release");

void BuildExtension()
{
	string project = Path.Combine(root, "extension", "nSDK Template.vcxproj");
	MSBuild(project, "Release Unicode");
	MSBuild(project, "Runtime Unicode");
}

void BuildInstaller()
{
	List<string> isccArgs = ["/Q"];
	if (version != null) isccArgs.Add($"/DMyAppVersion={version}");
	isccArgs.Add(Path.Combine(root, "setup", "installer.iss"));
	Run(Tools.FindIscc(), isccArgs, Path.Combine(root, "setup"));
	Console.WriteLine($"Installer written to {Path.Combine(root, "setup", "Output")}");
}

void MSBuild(string project, string configuration) =>
	Run(Tools.FindMSBuild(), [project, $"/p:Configuration={configuration}", "/p:Platform=Win32",
		"/m", "/nologo", "/v:minimal", "/restore"], Path.GetDirectoryName(project)!);

static string FindRepoRoot()
{
	foreach (string start in new[] { Environment.CurrentDirectory, AppContext.BaseDirectory })
	{
		for (var dir = new DirectoryInfo(start); dir != null; dir = dir.Parent)
		{
			if (Directory.Exists(Path.Combine(dir.FullName, "runtime"))
				&& Directory.Exists(Path.Combine(dir.FullName, "exporter")))
				return dir.FullName;
		}
	}
	throw new Exception("could not find the repository root");
}

static void Header(string step)
{
	Console.ForegroundColor = ConsoleColor.Cyan;
	Console.WriteLine($"\n==> {step}");
	Console.ResetColor();
}

static int Fail(string message)
{
	Console.ForegroundColor = ConsoleColor.Red;
	Console.Error.WriteLine($"error: {message}");
	Console.ResetColor();
	return 1;
}

static void Run(string exe, IEnumerable<string> arguments, string workingDir)
{
	var psi = new ProcessStartInfo(exe) { WorkingDirectory = workingDir, UseShellExecute = false };
	foreach (string a in arguments) psi.ArgumentList.Add(a);

	Console.ForegroundColor = ConsoleColor.DarkGray;
	Console.WriteLine($"> {Path.GetFileName(exe)} {string.Join(' ', psi.ArgumentList.Select(a => a.Contains(' ') ? $"\"{a}\"" : a))}");
	Console.ResetColor();

	using var process = Process.Start(psi) ?? throw new Exception($"failed to start {exe}");
	process.WaitForExit();
	if (process.ExitCode != 0)
		throw new Exception($"{Path.GetFileName(exe)} exited with code {process.ExitCode}");
}

static class Tools
{
	public static string FindMSBuild()
	{
		string vswhere = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),
			"Microsoft Visual Studio", "Installer", "vswhere.exe");
		if (File.Exists(vswhere))
		{
			var psi = new ProcessStartInfo(vswhere) { RedirectStandardOutput = true, UseShellExecute = false };
			foreach (string a in new[] { "-latest", "-prerelease", "-products", "*",
				"-requires", "Microsoft.Component.MSBuild", "-find", @"MSBuild\**\Bin\MSBuild.exe" })
				psi.ArgumentList.Add(a);
			using var p = Process.Start(psi)!;
			string? path = p.StandardOutput.ReadToEnd().Split('\n', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries).FirstOrDefault();
			p.WaitForExit();
			if (path != null && File.Exists(path)) return path;
		}
		return FindOnPath("MSBuild.exe") ?? throw new Exception(
			"MSBuild not found. Install Visual Studio with the \"Desktop development with C++\" workload.");
	}

	public static string FindIscc()
	{
		string[] candidates =
		[
			Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "Inno Setup 6", "ISCC.exe"),
			Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Programs", "Inno Setup 6", "ISCC.exe"),
		];
		return candidates.FirstOrDefault(File.Exists) ?? FindOnPath("ISCC.exe")
			?? throw new Exception("Inno Setup not found.");
	}

	static string? FindOnPath(string exe) =>
		(Environment.GetEnvironmentVariable("PATH") ?? "").Split(Path.PathSeparator)
			.Select(dir => Path.Combine(dir.Trim('"'), exe)).FirstOrDefault(File.Exists);
}

static class Toolchain
{
	public const string ZigVersion = "0.17.1";
	public const string CMakeVersion = "4.5.1";
	public const string NinjaVersion = "1.13.2";
	public const string EmsdkVersion = "7.0.3";

	public static async Task Setup(string dir)
	{
		await Ensure("Zig", ZigVersion, Path.Combine(dir, "zig"), "zig.exe", ["version"],
			$"https://ziglang.org/download/{ZigVersion}/zig-x86_64-windows-{ZigVersion}.zip", stripRoot: true,
			keep: name => name.StartsWith("zig-", StringComparison.OrdinalIgnoreCase)
				&& (name.EndsWith(".cmd", StringComparison.OrdinalIgnoreCase) || name.EndsWith(".cmake", StringComparison.OrdinalIgnoreCase)));

		await Ensure("CMake", CMakeVersion, Path.Combine(dir, "cmake"), Path.Combine("bin", "cmake.exe"), ["--version"],
			$"https://github.com/Kitware/CMake/releases/download/v{CMakeVersion}/cmake-{CMakeVersion}-windows-x86_64.zip", stripRoot: true);

		await Ensure("Ninja", NinjaVersion, Path.Combine(dir, "ninja"), "ninja.exe", ["--version"],
			$"https://github.com/ninja-build/ninja/releases/download/v{NinjaVersion}/ninja-win.zip", stripRoot: false);

		await EnsureEmsdk(Path.Combine(dir, "emsdk"));

		Prune(dir);
	}

	static readonly string[] Unused =
	[
		"emsdk/upstream/bin/clang-dxc.exe",
		"emsdk/upstream/bin/wasm32-clang.exe",
		"emsdk/upstream/bin/wasm32-clang++.exe",
		"emsdk/upstream/bin/wasm32-wasi-clang.exe",
		"emsdk/upstream/bin/wasm32-wasi-clang++.exe",
		"emsdk/upstream/bin/lld.exe",
		"emsdk/upstream/bin/clangd.exe",
		"emsdk/upstream/bin/wasm-fuzz-lattices.exe",
		"emsdk/upstream/bin/wasm-fuzz-types.exe",
		"emsdk/upstream/bin/wasm-reduce.exe",
		"emsdk/upstream/bin/wasm-shell.exe",

		"emsdk/upstream/emscripten/test",
		"emsdk/upstream/emscripten/docs",

		"emsdk/node/*/node_modules",

		"emsdk/.github",
		"emsdk/.circleci",
		"emsdk/bazel",
		"emsdk/docker",
		"emsdk/test",

		"cmake/doc",
		"cmake/man",
		"cmake/share/*/Help",
		"cmake/bin/cmake-gui.exe",
		"cmake/bin/cpack.exe",
		"cmake/bin/ctest.exe",
	];

	static void Prune(string dir)
	{
		foreach (string pattern in Unused)
		{
			IEnumerable<string> paths = [dir];
			foreach (string segment in pattern.Split('/'))
				paths = segment == "*"
					? paths.Where(Directory.Exists).SelectMany(Directory.GetDirectories)
					: paths.Select(p => Path.Combine(p, segment));

			foreach (string path in paths)
			{
				if (File.Exists(path))
					File.Delete(path);
				else if (Directory.Exists(path))
					Directory.Delete(path, true);
			}
		}
	}

	static async Task EnsureEmsdk(string dir)
	{
		string versionFile = Path.Combine(dir, "upstream", "emscripten", "emscripten-version.txt");
		string? installed = File.Exists(versionFile) ? File.ReadAllText(versionFile).Trim().Trim('"') : null;

		if (installed == EmsdkVersion)
		{
			Console.WriteLine($"Emscripten SDK {EmsdkVersion} already present");
		}
		else
		{
			Console.WriteLine(installed == null
				? $"Emscripten SDK missing, installing {EmsdkVersion}"
				: $"Emscripten SDK is the wrong version ({installed}), replacing with {EmsdkVersion}");

			Clean(dir, null);
			string zipPath = Path.Combine(Path.GetTempPath(), $"nuclearrt-emsdk-{EmsdkVersion}.zip");
			try
			{
				await Download($"https://github.com/emscripten-core/emsdk/archive/refs/tags/{EmsdkVersion}.zip", zipPath);
				Console.WriteLine($"Extracting to {dir}");
				Extract(zipPath, dir, stripRoot: true);
			}
			finally
			{
				File.Delete(zipPath);
			}

			RunEmsdk(dir, "install", EmsdkVersion);
			RunEmsdk(dir, "activate", EmsdkVersion);

			string downloads = Path.Combine(dir, "downloads");
			if (Directory.Exists(downloads)) Directory.Delete(downloads, true);

			File.Delete(Path.Combine(dir, ".emscripten.old"));

			if (!File.Exists(versionFile) || File.ReadAllText(versionFile).Trim().Trim('"') != EmsdkVersion)
				throw new Exception($"emsdk did not install Emscripten {EmsdkVersion}");
		}
	}

	static void RunEmsdk(string dir, params string[] args)
	{
		var psi = new ProcessStartInfo("cmd.exe") { WorkingDirectory = dir, UseShellExecute = false };
		psi.ArgumentList.Add("/c");
		psi.ArgumentList.Add(Path.Combine(dir, "emsdk.bat"));
		foreach (string a in args) psi.ArgumentList.Add(a);

		// don't let a separately installed emsdk on this machine leak into ours.
		foreach (string v in new[] { "EMSDK", "EM_CONFIG", "EM_CACHE", "EMSDK_NODE", "EMSDK_PYTHON" })
			psi.Environment.Remove(v);

		Console.WriteLine($"> emsdk {string.Join(' ', args)}");
		using var p = Process.Start(psi)!;
		p.WaitForExit();
		if (p.ExitCode != 0)
			throw new Exception($"emsdk {string.Join(' ', args)} exited with code {p.ExitCode}");
	}

	static async Task Ensure(string name, string version, string dir, string exe, string[] versionArgs,
		string url, bool stripRoot, Func<string, bool>? keep = null)
	{
		string exePath = Path.Combine(dir, exe);
		string? installed = File.Exists(exePath) ? GetVersionOutput(exePath, versionArgs) : null;
		if (installed != null && installed.Contains(version))
		{
			Console.WriteLine($"{name} {version} already present");
			return;
		}

		Console.WriteLine(installed == null
			? $"{name} missing, downloading {version}"
			: $"{name} is the wrong version ({installed.Split('\n')[0].Trim()}), replacing with {version}");

		Clean(dir, keep);
		string zipPath = Path.Combine(Path.GetTempPath(), $"nuclearrt-{name.ToLowerInvariant()}-{version}.zip");
		try
		{
			await Download(url, zipPath);
			Console.WriteLine($"Extracting to {dir}");
			Extract(zipPath, dir, stripRoot);
		}
		finally
		{
			File.Delete(zipPath);
		}

		if (!File.Exists(exePath))
			throw new Exception($"{name} archive did not contain {exe}");
	}

	static void Clean(string dir, Func<string, bool>? keep)
	{
		if (!Directory.Exists(dir)) return;
		foreach (string file in Directory.GetFiles(dir))
			if (keep == null || !keep(Path.GetFileName(file))) File.Delete(file);
		foreach (string sub in Directory.GetDirectories(dir))
			Directory.Delete(sub, true);
	}

	static async Task Download(string url, string destination)
	{
		Console.WriteLine($"GET {url}");
		using var http = new HttpClient { Timeout = TimeSpan.FromMinutes(30) };
		http.DefaultRequestHeaders.UserAgent.ParseAdd("nuclearrt-builder");
		
		using var response = await http.GetAsync(url, HttpCompletionOption.ResponseHeadersRead);

		if (!response.IsSuccessStatusCode)
			throw new Exception($"download failed: {(int)response.StatusCode} {response.ReasonPhrase} ({url})");

		long? total = response.Content.Headers.ContentLength;
		await using var source = await response.Content.ReadAsStreamAsync();
		await using var target = File.Create(destination);
		var buffer = new byte[1 << 16];
		long done = 0;
		int lastPercent = -1, read;
		while ((read = await source.ReadAsync(buffer)) > 0)
		{
			await target.WriteAsync(buffer.AsMemory(0, read));
			done += read;
			if (total is > 0 && (int)(done * 100 / total.Value) is var percent && percent != lastPercent)
			{
				lastPercent = percent;
				Console.Write($"\r  {done / 1048576} / {total.Value / 1048576} MiB ({percent}%)");
			}
		}
		Console.WriteLine();
	}

	static void Extract(string zipPath, string dir, bool stripRoot)
	{
		using var zip = ZipFile.OpenRead(zipPath);
		string fullDir = Path.GetFullPath(dir) + Path.DirectorySeparatorChar;
		foreach (var entry in zip.Entries)
		{
			string relative = entry.FullName.Replace('\\', '/');
			if (stripRoot)
			{
				int slash = relative.IndexOf('/');
				if (slash < 0) continue;
				relative = relative[(slash + 1)..];
			}
			if (relative.Length == 0) continue;

			string target = Path.GetFullPath(Path.Combine(dir, relative));
			if (!target.StartsWith(fullDir, StringComparison.OrdinalIgnoreCase))
				throw new Exception($"archive entry escapes target directory: {entry.FullName}");

			if (relative.EndsWith('/'))
			{
				Directory.CreateDirectory(target);
				continue;
			}
			Directory.CreateDirectory(Path.GetDirectoryName(target)!);
			entry.ExtractToFile(target, overwrite: true);
		}
	}

	static string? GetVersionOutput(string exe, string[] args)
	{
		try
		{
			var psi = new ProcessStartInfo(exe) { RedirectStandardOutput = true, RedirectStandardError = true, UseShellExecute = false };
			foreach (string a in args) psi.ArgumentList.Add(a);
			using var p = Process.Start(psi)!;
			string output = p.StandardOutput.ReadToEnd() + p.StandardError.ReadToEnd();
			p.WaitForExit();
			return output.Trim();
		}
		catch
		{
			return "unknown";
		}
	}
}

static class PrebuiltDeps
{
	public static void Build(string root)
	{
		string toolchain = Path.Combine(root, "setup", "toolchain");
		string source = Path.Combine(root, "runtime", "cmake", "prebuilt");
		string work = Path.Combine(root, "setup", "prebuilt-build");
		string cmake = Path.Combine(toolchain, "cmake", "bin", "cmake.exe");
		Directory.CreateDirectory(work);

		// everything the output depends on
		string stamp = string.Join("\n",
			$"deps {VersionsHash(root)}",
			$"zig {Toolchain.ZigVersion}",
			$"emsdk {Toolchain.EmsdkVersion}",
			$"cmake {Toolchain.CMakeVersion}");

		string[] common =
		[
			"-S", source,
			"-G", "Ninja",
			"-DCMAKE_BUILD_TYPE=Release",
			$"-DCMAKE_MAKE_PROGRAM={Path.Combine(toolchain, "ninja", "ninja.exe")}",
			$"-DNUCLEARRT_DEPS_CACHE={Path.Combine(work, "src")}",
		];

		BuildPlatform("windows", cmake, null,
			[.. common, $"-DCMAKE_TOOLCHAIN_FILE={Path.Combine(toolchain, "zig", "zig-toolchain.cmake")}"],
			toolchain, work, stamp);

		BuildPlatform("web", cmake, Path.Combine(toolchain, "emsdk", "upstream", "emscripten", "emcmake.exe"),
			common, toolchain, work, stamp);
	}

	static void BuildPlatform(string platform, string cmake, string? launcher, string[] configureArgs,
		string toolchain, string work, string stamp)
	{
		string prefix = Path.Combine(toolchain, "prebuilt", platform);
		string build = Path.Combine(work, platform);
		string stampFile = Path.Combine(prefix, "builder.stamp");

		if (File.Exists(stampFile) && File.ReadAllText(stampFile) == stamp)
		{
			Console.WriteLine($"Prebuilt {platform} dependencies up to date");
			return;
		}

		Console.WriteLine($"Building prebuilt {platform} dependencies");
		if (Directory.Exists(prefix)) Directory.Delete(prefix, true);
		if (Directory.Exists(build)) Directory.Delete(build, true);

		string[] configure = [.. configureArgs, "-B", build, $"-DCMAKE_INSTALL_PREFIX={prefix}"];
		if (launcher == null) RunProcess(cmake, configure, work);
		else RunProcess(launcher, [cmake, .. configure], work);

		RunProcess(cmake, ["--build", build, "--parallel"], work);
		RunProcess(cmake, ["--install", build], work);

		File.WriteAllText(stampFile, stamp);
	}

	// rebuild when the dependency versions or revision change
	static string VersionsHash(string root)
	{
		string content = File.ReadAllText(Path.Combine(root, "runtime", "cmake", "dependency_versions.cmake")).Replace("\r", "");
		return Convert.ToHexStringLower(System.Security.Cryptography.SHA256.HashData(System.Text.Encoding.UTF8.GetBytes(content)));
	}

	static void RunProcess(string exe, IEnumerable<string> arguments, string workingDir)
	{
		var psi = new ProcessStartInfo(exe) { WorkingDirectory = workingDir, UseShellExecute = false };
		foreach (string a in arguments) psi.ArgumentList.Add(a);

		// don't let a separately installed emsdk on this machine leak into ours
		foreach (string v in new[] { "EMSDK", "EM_CONFIG", "EM_CACHE", "EMSDK_NODE", "EMSDK_PYTHON" })
			psi.Environment.Remove(v);

		Console.ForegroundColor = ConsoleColor.DarkGray;
		Console.WriteLine($"> {Path.GetFileName(exe)} {string.Join(' ', psi.ArgumentList.Select(a => a.Contains(' ') ? $"\"{a}\"" : a))}");
		Console.ResetColor();

		using var process = Process.Start(psi) ?? throw new Exception($"failed to start {exe}");
		process.WaitForExit();
		if (process.ExitCode != 0)
			throw new Exception($"{Path.GetFileName(exe)} exited with code {process.ExitCode}");
	}
}
