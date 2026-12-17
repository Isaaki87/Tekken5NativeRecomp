// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 Tekken 5 Native Recomp contributors
// Maintainer tool: the release signing key. ECDSA P-256 over SHA-256, signature r||s in base64, as the launcher checks it.
//   t5sign keygen <private key file> <public key file>   the private file must stay off Git (private/ is ignored)
//   t5sign sign <private key file> <file>                writes <file>.sig
//   t5sign verify <public key file> <file>               exit 0 when <file>.sig is valid
using System;
using System.IO;
using System.Security.Cryptography;

static class T5Sign
{
    static int Main(string[] a)
    {
        try
        {
            if (a.Length == 3 && a[0] == "keygen")
            {
                if (File.Exists(a[1])) { Console.Error.WriteLine(a[1] + " exists: nothing done"); return 1; }
                var p = new CngKeyCreationParameters { ExportPolicy = CngExportPolicies.AllowPlaintextExport };
                using (var k = CngKey.Create(CngAlgorithm.ECDsaP256, null, p))
                {
                    File.WriteAllText(a[1], Convert.ToBase64String(k.Export(CngKeyBlobFormat.EccPrivateBlob)) + "\n");
                    File.WriteAllText(a[2], Convert.ToBase64String(k.Export(CngKeyBlobFormat.EccPublicBlob)) + "\n");
                }
                return 0;
            }
            if (a.Length == 3 && a[0] == "sign")
            {
                using (var k = CngKey.Import(Convert.FromBase64String(File.ReadAllText(a[1]).Trim()), CngKeyBlobFormat.EccPrivateBlob))
                using (var e = new ECDsaCng(k))
                {
                    byte[] sig = e.SignData(File.ReadAllBytes(a[2]), HashAlgorithmName.SHA256);
                    File.WriteAllText(a[2] + ".sig", Convert.ToBase64String(sig) + "\n");
                }
                return 0;
            }
            if (a.Length == 3 && a[0] == "verify")
            {
                using (var k = CngKey.Import(Convert.FromBase64String(File.ReadAllText(a[1]).Trim()), CngKeyBlobFormat.EccPublicBlob))
                using (var e = new ECDsaCng(k))
                {
                    bool ok = e.VerifyData(File.ReadAllBytes(a[2]), Convert.FromBase64String(File.ReadAllText(a[2] + ".sig").Trim()), HashAlgorithmName.SHA256);
                    Console.WriteLine(ok ? "valid" : "NOT VALID");
                    return ok ? 0 : 1;
                }
            }
        }
        catch (Exception e)
        {
            Console.Error.WriteLine("t5sign: " + e.Message);
            return 1;
        }
        Console.Error.WriteLine("usage: t5sign keygen <private> <public> | sign <private> <file> | verify <public> <file>");
        return 2;
    }
}
