module;

#include <string>
#include "ServiceModel/PublicFabricTypes.h"
#include <FabricRuntime.h>
#include "Common/ComStringResult.h"

namespace Common { struct ConfigSettings; }
namespace ServiceModel
{
    struct DigestedCodePackageDescription;
    struct ConfigPackageDescription;
    struct DataPackageDescription;
}

export module opensf.hosting.packages;

export using ::IFabricCodePackage;
export using ::IFabricCodePackageChangeHandler;
export using ::IFabricConfigurationPackage;
export using ::IFabricConfigurationPackageChangeHandler;
export using ::IFabricDataPackage;
export using ::IFabricDataPackageChangeHandler;
export using ::IFabricStringListResult;
export using ::IFabricStringResult;
export using ::IID_IFabricCodePackage;
export using ::IID_IFabricConfigurationPackage;
export using ::IID_IFabricDataPackage;

export namespace Common
{
    using ::Common::ComPointer;
    using ::Common::ComStringCollectionResult;
    using ::Common::ComStringResult;
    using ::Common::ComUtility;
}

namespace Common { using ::Common::ComSecureStringResult; }

namespace Hosting2
{
    class ComCodePackage :
        public IFabricCodePackage2,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComCodePackage)

        BEGIN_COM_INTERFACE_LIST(ComCodePackage)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricCodePackage)
            COM_INTERFACE_ITEM(IID_IFabricCodePackage, IFabricCodePackage)
            COM_INTERFACE_ITEM(IID_IFabricCodePackage2, IFabricCodePackage2)
        END_COM_INTERFACE_LIST()

    public:
        ComCodePackage(
            ServiceModel::DigestedCodePackageDescription const & package,
            std::wstring const & serviceManifestName,
            std::wstring const & serviceManifestVersion,
            std::wstring const & path);
        virtual ~ComCodePackage();

        const FABRIC_CODE_PACKAGE_DESCRIPTION * STDMETHODCALLTYPE get_Description(void);

        const FABRIC_RUNAS_POLICY_DESCRIPTION * STDMETHODCALLTYPE get_SetupEntryPointRunAsPolicy(void);

        const FABRIC_RUNAS_POLICY_DESCRIPTION * STDMETHODCALLTYPE get_EntryPointRunAsPolicy(void);

        LPCWSTR STDMETHODCALLTYPE get_Path(void);

    private:
        Common::ScopedHeap heap_;
        Common::ReferencePointer<FABRIC_CODE_PACKAGE_DESCRIPTION> codePackageDescription_;
        Common::ReferencePointer<FABRIC_RUNAS_POLICY_DESCRIPTION> setupRunAsPolicy_;
        Common::ReferencePointer<FABRIC_RUNAS_POLICY_DESCRIPTION> runAsPolicy_;
        std::wstring path_;
    };

    class ComConfigPackage :
        public IFabricConfigurationPackage2,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComConfigPackage)

        BEGIN_COM_INTERFACE_LIST(ComConfigPackage)
          COM_INTERFACE_ITEM(IID_IUnknown, IFabricConfigurationPackage)
          COM_INTERFACE_ITEM(IID_IFabricConfigurationPackage, IFabricConfigurationPackage)
          COM_INTERFACE_ITEM(IID_IFabricConfigurationPackage2, IFabricConfigurationPackage2)
        END_COM_INTERFACE_LIST()

    public:
        ComConfigPackage(
            ServiceModel::ConfigPackageDescription const & configPackageDescription,
            std::wstring const& serviceManifestName,
            std::wstring const& serviceManifestVersion,
            std::wstring const& path,
            Common::ConfigSettings const & configSettings);

        virtual ~ComConfigPackage();

        const FABRIC_CONFIGURATION_PACKAGE_DESCRIPTION * STDMETHODCALLTYPE get_Description(void);

        LPCWSTR STDMETHODCALLTYPE get_Path(void);

        const FABRIC_CONFIGURATION_SETTINGS * STDMETHODCALLTYPE get_Settings(void);

        HRESULT STDMETHODCALLTYPE GetSection(
            /* [in] */ LPCWSTR sectionName,
            /* [retval][out] */ const FABRIC_CONFIGURATION_SECTION **bufferedValue);

        HRESULT STDMETHODCALLTYPE GetValue(
            /* [in] */ LPCWSTR sectionName,
            /* [in] */ LPCWSTR parameterName,
            /* [out] */ BOOLEAN *isEncrypted,
            /* [retval][out] */ LPCWSTR *bufferedValue);

        HRESULT STDMETHODCALLTYPE GetValues(
            /* [in] */ LPCWSTR sectionName,
            /* [in] */ LPCWSTR parameterPrefix,
            /* [out, retval] */ FABRIC_CONFIGURATION_PARAMETER_LIST ** bufferedValue);

        HRESULT STDMETHODCALLTYPE DecryptValue(
            /* [in] */ LPCWSTR encryptedValue,
            /* [out, retval] */ IFabricStringResult ** decryptedValue);


    private:
        static HRESULT FindSection(
            const FABRIC_CONFIGURATION_SETTINGS * settings,
            LPCWSTR sectionName,
            const FABRIC_CONFIGURATION_SECTION **section);

        static HRESULT FindParameter(
            const FABRIC_CONFIGURATION_SECTION * section,
            LPCWSTR parameterName,
            const FABRIC_CONFIGURATION_PARAMETER **parameter);

    private:
        Common::ScopedHeap heap_;
        Common::ReferencePointer<FABRIC_CONFIGURATION_PACKAGE_DESCRIPTION> configPackageDescription_;
        std::wstring path_;
        Common::ReferencePointer<FABRIC_CONFIGURATION_SETTINGS> configSettings_;
    };

    class ComDataPackage :
        public IFabricDataPackage,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComDataPackage)

        COM_INTERFACE_LIST1(
            ComDataPackage,
            IID_IFabricDataPackage,
            IFabricDataPackage)

    public:
        ComDataPackage(
            ServiceModel::DataPackageDescription const & dataPackageDescription,
            std::wstring const& serviceManifestName,
            std::wstring const& serviceManifestVersion,
            std::wstring const& path);
        ~ComDataPackage();

        const FABRIC_DATA_PACKAGE_DESCRIPTION * STDMETHODCALLTYPE get_Description(void);

        LPCWSTR STDMETHODCALLTYPE get_Path(void);

    private:
        Common::ScopedHeap heap_;
        Common::ReferencePointer<FABRIC_DATA_PACKAGE_DESCRIPTION> dataPackageDescription_;
        std::wstring path_;
    };
}

export namespace Hosting2
{
    Common::ComPointer<IFabricCodePackage> CreateCodePackage(
        ServiceModel::DigestedCodePackageDescription const & package,
        std::wstring const & manifestName,
        std::wstring const & manifestVersion,
        std::wstring const & path)
    {
        return Common::make_com<ComCodePackage, IFabricCodePackage>(
            package, manifestName, manifestVersion, path);
    }

    Common::ComPointer<IFabricConfigurationPackage> CreateConfigPackage(
        ServiceModel::ConfigPackageDescription const & package,
        std::wstring const & manifestName,
        std::wstring const & manifestVersion,
        std::wstring const & path,
        Common::ConfigSettings const & settings)
    {
        return Common::make_com<ComConfigPackage, IFabricConfigurationPackage>(
            package, manifestName, manifestVersion, path, settings);
    }

    Common::ComPointer<IFabricDataPackage> CreateDataPackage(
        ServiceModel::DataPackageDescription const & package,
        std::wstring const & manifestName,
        std::wstring const & manifestVersion,
        std::wstring const & path)
    {
        return Common::make_com<ComDataPackage, IFabricDataPackage>(
            package, manifestName, manifestVersion, path);
    }
}
