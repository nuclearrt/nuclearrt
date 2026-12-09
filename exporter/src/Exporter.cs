using CTFAK.FileReaders;
using CTFAK.CCN;
using CTFAK.MFA;
using CTFAK.EXE;

public class Exporter
{
	public static Exporter Instance { get; private set; }

	private readonly IFileReader _ccnReader;
	private readonly IFileReader _mfaReader;
	private readonly DirectoryInfo _runtimeBasePath;
	private readonly DirectoryInfo _outputPath;
	private readonly ProjectConfig _config;

	private readonly AppDataExporter _appDataExporter;
	private readonly ObjectInfoExporter _objectInfoExporter;
	private readonly ImageBankExporter _imageBankExporter;
	private readonly SoundBankExporter _soundBankExporter;
	private readonly FontBankExporter _fontBankExporter;
	private readonly EffectBankExporter _effectBankExporter;
	private readonly FrameExporter _frameExporter;
	private readonly ProjectFileExporter _projectFileExporter;
	private readonly ExtensionFolderExporter _extensionFolderExporter;
	private readonly IconExporter _iconExporter;

	public GameData GameData => (_ccnReader as CCNFileReader).Data;
	public MFAData MfaData => (_mfaReader as MFAFileReader).Data;
	public DirectoryInfo RuntimeBasePath => _runtimeBasePath;
	public DirectoryInfo OutputPath => _outputPath;
	public ProjectConfig Config => _config;
	public int CurrentFrame { get; set; } = -1;

	public Exporter(IFileReader ccnReader, IFileReader mfaReader, ProjectConfig config, DirectoryInfo runtimeBasePath, DirectoryInfo outputPath)
	{
		Instance = this;

		_ccnReader = ccnReader;
		_mfaReader = mfaReader;
		_config = config;
		_runtimeBasePath = runtimeBasePath;
		_outputPath = outputPath;

		_appDataExporter = new AppDataExporter(this);
		_objectInfoExporter = new ObjectInfoExporter(this);
		_imageBankExporter = new ImageBankExporter(this);
		_soundBankExporter = new SoundBankExporter(this);
		_fontBankExporter = new FontBankExporter(this);
		_effectBankExporter = new EffectBankExporter(this);
		_frameExporter = new FrameExporter(this);
		_projectFileExporter = new ProjectFileExporter(this);
		_extensionFolderExporter = new ExtensionFolderExporter(this);
		_iconExporter = new IconExporter(this);
	}

	public void Export()
	{
		// copy runtime base path files to the output path
		FileUtils.CopyFilesRecursively(RuntimeBasePath.FullName, OutputPath.FullName);

		_projectFileExporter.Export();
		_extensionFolderExporter.Export();
		_appDataExporter.Export();
		_objectInfoExporter.Export();
		_imageBankExporter.Export();
		_soundBankExporter.Export();
		_fontBankExporter.Export();
		_effectBankExporter.Export();
		_frameExporter.Export();
		_iconExporter.Export();
	}
}
