using System;
using System.Runtime.InteropServices;

[assembly: DefaultDllImportSearchPaths(DllImportSearchPath.System32)]

public static class EmbedLanguageTransforms
{
    [DllImport("msi.dll", CharSet = CharSet.Unicode, ExactSpelling = true)]
    private static extern uint MsiOpenDatabaseW(string path, IntPtr persist, out uint database);
    [DllImport("msi.dll", CharSet = CharSet.Unicode, ExactSpelling = true)]
    private static extern uint MsiDatabaseOpenViewW(uint database, string query, out uint view);
    [DllImport("msi.dll", ExactSpelling = true)]
    private static extern uint MsiCreateRecord(uint fields);
    [DllImport("msi.dll", CharSet = CharSet.Unicode, ExactSpelling = true)]
    private static extern uint MsiRecordSetStringW(uint record, uint field, string value);
    [DllImport("msi.dll", CharSet = CharSet.Unicode, ExactSpelling = true)]
    private static extern uint MsiRecordSetStreamW(uint record, uint field, string path);
    [DllImport("msi.dll", ExactSpelling = true)]
    private static extern uint MsiViewExecute(uint view, uint record);
    [DllImport("msi.dll", ExactSpelling = true)]
    private static extern uint MsiViewModify(uint view, int mode, uint record);
    [DllImport("msi.dll", ExactSpelling = true)]
    private static extern uint MsiDatabaseCommit(uint database);
    [DllImport("msi.dll", ExactSpelling = true)]
    private static extern uint MsiCloseHandle(uint handle);

    public static void Add(string package, string[] languages, string[] transforms)
    {
        Check(MsiOpenDatabaseW(package, new IntPtr(1), out uint database), "Open MSI for transaction");
        try
        {
            const string sql = "SELECT `Name`, `Data` FROM `_Storages`";
            Check(MsiDatabaseOpenViewW(database, sql, out uint view), "Open transform storage");
            try
            {
                Check(MsiViewExecute(view, 0), "Read transform storage");
                for (int index = 0; index < languages.Length; ++index)
                {
                    uint record = MsiCreateRecord(2);
                    if (record == 0)
                        throw new InvalidOperationException("Could not create transform record.");
                    try
                    {
                        Check(MsiRecordSetStringW(record, 1, languages[index]), "Set transform language");
                        Check(MsiRecordSetStreamW(record, 2, transforms[index]), "Load transform");
                        const int insert = 1; // MSIMODIFY_INSERT
                        Check(MsiViewModify(view, insert, record), "Add transform");
                    }
                    finally
                    {
                        MsiCloseHandle(record);
                    }
                }
            }
            finally
            {
                MsiCloseHandle(view);
            }
            Check(MsiDatabaseCommit(database), "Commit language transforms");
        }
        finally
        {
            MsiCloseHandle(database);
        }
    }

    private static void Check(uint result, string operation)
    {
        if (result != 0)
            throw new InvalidOperationException($"{operation} failed (Windows Installer {result}).");
    }
}
